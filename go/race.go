package main

import (
	"bufio"
	"fmt"
	"math/rand"
	"os"
	"runtime"
	"sync"
	"sync/atomic"
	"time"
)

type event struct {
	participant int
	symbol      byte
}
type barrier struct {
	mutex                      sync.Mutex
	cond                       *sync.Cond
	total, waiting, generation int
}

func newBarrier(n int) *barrier {
	b := &barrier{total: n}
	b.cond = sync.NewCond(&b.mutex)
	return b
}
func (b *barrier) wait() {
	b.mutex.Lock()
	generation := b.generation
	b.waiting++
	if b.waiting == b.total {
		b.waiting = 0
		b.generation++
		b.cond.Broadcast()
	} else {
		for generation == b.generation {
			b.cond.Wait()
		}
	}
	b.mutex.Unlock()
}

type monitor struct {
	mutex  sync.Mutex
	events []event
}

func (m *monitor) add(e event) { m.mutex.Lock(); m.events = append(m.events, e); m.mutex.Unlock() }

type syncMethod int

const (
	methodMutex syncMethod = iota
	methodSemaphore
	methodBarrier
	methodSpinLock
	methodSpinWait
	methodMonitor
)

func runMethod(method syncMethod, tracks []string) ([]event, []int) {
	count, length := len(tracks), len(tracks[0])
	events := make([]event, 0, count*length)
	stage := make([]byte, count)
	var mutex sync.Mutex
	var finishMutex sync.Mutex
	finishOrder := make([]int, 0, count)
	semaphore := make(chan struct{}, 1)
	semaphore <- struct{}{}
	gate := newBarrier(count)
	startLine := newBarrier(count)
	mon := monitor{events: make([]event, 0, count*length)}
	var spin int32
	var wait sync.WaitGroup
	for id := 0; id < count; id++ {
		wait.Add(1)
		go func(id int) {
			defer wait.Done()
			startLine.wait()
			for step := 0; step < length; step++ {
				e := event{id, tracks[id][step]}
				switch method {
				case methodMutex:
					mutex.Lock()
					events = append(events, e)
					mutex.Unlock()
				case methodSemaphore:
					<-semaphore
					events = append(events, e)
					semaphore <- struct{}{}
				case methodBarrier:
					stage[id] = e.symbol
					gate.wait()
					if id == 0 {
						for i := 0; i < count; i++ {
							events = append(events, event{i, stage[i]})
						}
					}
					gate.wait()
				case methodSpinLock:
					for !atomic.CompareAndSwapInt32(&spin, 0, 1) {
					}
					events = append(events, e)
					atomic.StoreInt32(&spin, 0)
				case methodSpinWait:
					for !atomic.CompareAndSwapInt32(&spin, 0, 1) {
						runtime.Gosched()
					}
					events = append(events, e)
					atomic.StoreInt32(&spin, 0)
				case methodMonitor:
					mon.add(e)
				}
			}
			finishMutex.Lock()
			finishOrder = append(finishOrder, id)
			finishMutex.Unlock()
		}(id)
	}
	wait.Wait()
	if method == methodMonitor {
		return mon.events, finishOrder
	}
	return events, finishOrder
}
func runRace(scanner *bufio.Scanner) {
	fmt.Print("Число участников (1..32), символов (1..200), повторов (1..100): ")
	line, err := readLine(scanner)
	var count, length, repeats int
	scanned, scanErr := fmt.Sscan(line, &count, &length, &repeats)
	if err != nil || scanErr != nil || scanned != 3 || count < 1 || count > 32 || length < 1 || length > 200 || repeats < 1 || repeats > 100 {
		fmt.Fprintln(os.Stderr, "Некорректные параметры гонки.")
		return
	}
	generator := rand.New(rand.NewSource(time.Now().UnixNano()))
	tracks := make([]string, count)
	for i := range tracks {
		track := make([]byte, length)
		for j := range track {
			track[j] = byte(33 + generator.Intn(94))
		}
		tracks[i] = string(track)
	}
	fmt.Println("Одинаковые дорожки для всех способов:")
	for i, track := range tracks {
		fmt.Printf("Участник %d: %s\n", i+1, track)
	}
	names := []string{"Mutex", "Semaphore", "Barrier", "SpinLock", "SpinWait", "Monitor"}
	for method, name := range names {
		var total time.Duration
		var events []event
		var finishOrder []int
		for repeat := 0; repeat < repeats; repeat++ {
			start := time.Now()
			events, finishOrder = runMethod(syncMethod(method), tracks)
			total += time.Since(start)
			actual := make([][]byte, count)
			for _, e := range events {
				actual[e.participant] = append(actual[e.participant], e.symbol)
			}
			for i := range tracks {
				if string(actual[i]) != tracks[i] {
					fmt.Fprintln(os.Stderr, "Ошибка: журнал не совпадает с дорожками.")
					return
				}
			}
		}
		fmt.Printf("\n%s: %.2f мкс в среднем; событий: %d\nПорядок: ", name, float64(total.Nanoseconds())/1000/float64(repeats), len(events))
		for _, e := range events {
			fmt.Printf("[%d:%c] ", e.participant+1, e.symbol)
		}
		fmt.Println("\nПорядок завершения участников:")
		for place, id := range finishOrder {
			fmt.Printf("%d место: участник %d\n", place+1, id+1)
		}
	}
}
