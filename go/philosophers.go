package main

import (
	"bufio"
	"fmt"
	"sync"
	"time"
)

func dine(id, count, meals int, forks []sync.Mutex, gate chan struct{}, output *sync.Mutex, eaten []int, wait *sync.WaitGroup) {
	defer wait.Done()
	ownFork, neighborFork := id, (id+1)%count
	for meal := 1; meal <= meals; meal++ {
		output.Lock()
		fmt.Printf("Философ %d: размышляет\n", id+1)
		output.Unlock()
		time.Sleep(time.Millisecond)
		output.Lock()
		fmt.Printf("Философ %d: хочу есть; слуга запрашивает вилки\n", id+1)
		output.Unlock()
		// Канал допускает к захвату вилок не более count-1 философов.
		gate <- struct{}{}
		forks[ownFork].Lock()
		forks[neighborFork].Lock()
		output.Lock()
		fmt.Printf("Слуга %d: вилки %d и %d получены; философ %d ест (приём %d)\n", id+1, ownFork+1, neighborFork+1, id+1, meal)
		output.Unlock()
		time.Sleep(time.Millisecond)
		eaten[id]++
		output.Lock()
		fmt.Printf("Философ %d: закончил; слуга возвращает вилки\n", id+1)
		output.Unlock()
		forks[neighborFork].Unlock()
		forks[ownFork].Unlock()
		<-gate
	}
}

func runPhilosophers(scanner *bufio.Scanner) {
	fmt.Print("Число философов (2..10) и приёмов пищи каждого (1..20): ")
	line, err := readLine(scanner)
	var count, meals int
	scanned, scanErr := fmt.Sscan(line, &count, &meals)
	if err != nil || scanErr != nil || scanned != 2 || count < 2 || count > 10 || meals < 1 || meals > 20 {
		fmt.Println("Некорректные параметры задачи философов.")
		return
	}
	forks := make([]sync.Mutex, count)
	eaten := make([]int, count)
	gate := make(chan struct{}, count-1)
	var output sync.Mutex
	var wait sync.WaitGroup
	for id := 0; id < count; id++ {
		wait.Add(1)
		go dine(id, count, meals, forks, gate, &output, eaten, &wait)
	}
	wait.Wait()
	fmt.Println("Результат:")
	for id := 0; id < count; id++ {
		fmt.Printf("Философ %d: приёмов пищи %d\n", id+1, eaten[id])
	}
	fmt.Println("Все философы завершили работу.")
}
