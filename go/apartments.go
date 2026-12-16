package main

import (
	"bufio"
	"fmt"
	"math"
	"math/rand"
	"os"
	"strconv"
	"strings"
	"sync"
	"time"
)

type Apartment struct {
	address  string
	rooms    int
	price    int64 // Стоимость в копейках.
	distance float64
}

type Part struct {
	sum      int64
	count    int
	selected []int
}

type Result struct {
	average  float64
	count    int
	selected []int
}

func calculatePart(apartments []Apartment, begin, end int, part *Part) {
	for i := begin; i < end; i++ {
		if apartments[i].distance < 1 {
			part.sum += apartments[i].price
			part.count++
		}
	}
}

func selectPart(apartments []Apartment, begin, end int, sum int64, count int, part *Part) {
	for i := begin; i < end; i++ {
		if apartments[i].distance < 1 && apartments[i].price*int64(count) < sum {
			part.selected = append(part.selected, i)
		}
	}
}

func processApartments(apartments []Apartment, threadCount int, parallel bool) Result {
	result := Result{}
	if len(apartments) == 0 {
		return result
	}
	if !parallel {
		threadCount = 1
	}
	if threadCount > len(apartments) {
		threadCount = len(apartments)
	}
	parts := make([]Part, threadCount)
	var wait sync.WaitGroup
	// Каждая горутина обрабатывает свой участок и записывает в свою ячейку.
	for i := 0; i < threadCount; i++ {
		begin, end := len(apartments)*i/threadCount, len(apartments)*(i+1)/threadCount
		if parallel {
			wait.Add(1)
			go func(index, begin, end int) {
				defer wait.Done()
				calculatePart(apartments, begin, end, &parts[index])
			}(i, begin, end)
		} else {
			calculatePart(apartments, begin, end, &parts[i])
		}
	}
	wait.Wait()
	var sum int64
	for _, part := range parts {
		sum += part.sum
		result.count += part.count
	}
	if result.count == 0 {
		return result
	}
	result.average = float64(sum) / float64(result.count) / 100
	for i := 0; i < threadCount; i++ {
		begin, end := len(apartments)*i/threadCount, len(apartments)*(i+1)/threadCount
		if parallel {
			wait.Add(1)
			go func(index, begin, end int) {
				defer wait.Done()
				selectPart(apartments, begin, end, sum, result.count, &parts[index])
			}(i, begin, end)
		} else {
			selectPart(apartments, begin, end, sum, result.count, &parts[i])
		}
	}
	wait.Wait()
	for _, part := range parts {
		result.selected = append(result.selected, part.selected...)
	}
	return result
}

func readLine(scanner *bufio.Scanner) (string, error) {
	if !scanner.Scan() {
		return "", fmt.Errorf("не удалось прочитать строку")
	}
	return strings.TrimSpace(scanner.Text()), nil
}

func runApartments(scanner *bufio.Scanner) {
	fmt.Print("Ввод данных: 1 — вручную, 2 — случайная генерация: ")
	modeLine, modeErr := readLine(scanner)
	inputMode, modeErr2 := strconv.Atoi(modeLine)
	if modeErr != nil || modeErr2 != nil || (inputMode != 1 && inputMode != 2) {
		fmt.Fprintln(os.Stderr, "Неверный способ ввода.")
		return
	}
	fmt.Print("Количество квартир: ")
	line, err := readLine(scanner)
	n, numberErr := strconv.Atoi(line)
	if err != nil || numberErr != nil || n < 0 || n > 1000000 {
		fmt.Fprintln(os.Stderr, "Ошибка: количество должно быть от 0 до 1000000.")
		os.Exit(1)
	}
	fmt.Print("Количество потоков: ")
	line, err = readLine(scanner)
	threadCount, numberErr := strconv.Atoi(line)
	if err != nil || numberErr != nil || threadCount < 1 || threadCount > 1000 {
		fmt.Fprintln(os.Stderr, "Ошибка: количество потоков должно быть от 1 до 1000.")
		os.Exit(1)
	}
	apartments := make([]Apartment, n)
	if inputMode == 2 {
		generator := rand.New(rand.NewSource(time.Now().UnixNano()))
		for i := range apartments {
			apartments[i] = Apartment{address: fmt.Sprintf("Квартира %d", i+1), rooms: 1 + generator.Intn(5), price: int64(10000+generator.Intn(140001)) * 100, distance: float64(generator.Intn(3001)) / 1000}
		}
		fmt.Printf("Сгенерировано квартир: %d\n", n)
	} else {
		for i := range apartments {
			fmt.Printf("Квартира %d: адрес: ", i+1)
			apartments[i].address, err = readLine(scanner)
			if err != nil || apartments[i].address == "" {
				fmt.Fprintln(os.Stderr, "Ошибка: пустой адрес.")
				os.Exit(1)
			}
			for {
				fmt.Print("Комнаты, стоимость (руб.), расстояние до метро (км): ")
				var fields []string
				for len(fields) < 3 {
					line, err = readLine(scanner)
					if err != nil {
						fmt.Fprintln(os.Stderr, "Ввод завершён.")
						return
					}
					fields = append(fields, strings.Fields(line)...)
				}
				rooms, roomsErr := strconv.Atoi(fields[0])
				priceRubles, priceErr := strconv.ParseFloat(strings.ReplaceAll(fields[1], ",", "."), 64)
				distance, distanceErr := strconv.ParseFloat(strings.ReplaceAll(fields[2], ",", "."), 64)
				if len(fields) != 3 || roomsErr != nil || priceErr != nil || distanceErr != nil {
					fmt.Fprintln(os.Stderr, "Ошибка: введите три числа. Повторите ввод данных квартиры.")
					continue
				}
				if rooms < 1 {
					fmt.Fprintln(os.Stderr, "Ошибка: число комнат должно быть не меньше 1.")
				} else if math.IsNaN(priceRubles) || math.IsInf(priceRubles, 0) || priceRubles < 0 || priceRubles > 1000000000 || math.Abs(priceRubles*100-math.Round(priceRubles*100)) > 0.00001 {
					fmt.Fprintln(os.Stderr, "Ошибка: стоимость должна быть от 0 до 1000000000 рублей, не более двух знаков после точки.")
				} else if math.IsNaN(distance) || math.IsInf(distance, 0) || distance < 0 {
					fmt.Fprintln(os.Stderr, "Ошибка: расстояние должно быть неотрицательным числом.")
				} else {
					apartments[i].rooms = rooms
					apartments[i].price = int64(math.Round(priceRubles * 100))
					apartments[i].distance = distance
					break
				}
				fmt.Fprintln(os.Stderr, "Повторите ввод трёх значений для этой квартиры.")
			}
		}
	}
	start := time.Now()
	sequential := processApartments(apartments, 1, false)
	middle := time.Now()
	parallel := processApartments(apartments, threadCount, true)
	finish := time.Now()
	fmt.Printf("\nВремя последовательной обработки: %.2f мкс\n", float64(middle.Sub(start).Nanoseconds())/1000)
	fmt.Printf("Время многопоточной обработки: %.2f мкс\n", float64(finish.Sub(middle).Nanoseconds())/1000)
	fmt.Printf("Квартир ближе 1 км: %d\n", parallel.count)
	if parallel.count == 0 {
		fmt.Println("Средняя стоимость не определена: подходящих квартир нет.")
		return
	}
	fmt.Printf("Средняя стоимость: %.2f руб.\n", parallel.average)
	fmt.Println("Квартиры дешевле средней:")
	if len(parallel.selected) == 0 {
		fmt.Println("Нет подходящих квартир.")
	}
	fmt.Printf("Найдено квартир: %d\n", len(parallel.selected))
	limit := len(parallel.selected)
	if limit > 20 && inputMode == 2 {
		fmt.Print("Вывод: 1 — все квартиры, 2 — первые 20: ")
		outputLine, outputErr := readLine(scanner)
		choice, parseErr := strconv.Atoi(outputLine)
		if outputErr != nil || parseErr != nil || (choice != 1 && choice != 2) {
			fmt.Fprintln(os.Stderr, "Неверный вариант вывода.")
			return
		}
		if choice == 2 {
			limit = 20
		}
	}
	for _, i := range parallel.selected[:limit] {
		a := apartments[i]
		fmt.Printf("%s; комнат: %d; цена: %.2f руб.; до метро: %.2f км\n", a.address, a.rooms, float64(a.price)/100, a.distance)
	}
	same := sequential.count == parallel.count && len(sequential.selected) == len(parallel.selected) && math.Abs(sequential.average-parallel.average) <= 1e-8*math.Max(1, math.Abs(sequential.average))
	if same {
		for i := range sequential.selected {
			if sequential.selected[i] != parallel.selected[i] {
				same = false
				break
			}
		}
	}
	if !same {
		fmt.Fprintln(os.Stderr, "Внимание: результаты обработки различаются.")
		os.Exit(1)
	}
}
