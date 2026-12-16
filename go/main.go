package main

import (
	"bufio"
	"fmt"
	"os"
	"strconv"
)

func main() {
	scanner := bufio.NewScanner(os.Stdin)
	for {
		fmt.Print("\n1. Гонка символов и синхронизация\n2. Квартиры (вариант 21)\n3. Обедающие философы (вариант 2)\n0. Выход\nВыберите задание: ")
		line, err := readLine(scanner)
		if err != nil {
			return
		}
		choice, err := strconv.Atoi(line)
		if err != nil {
			fmt.Println("Введите номер пункта меню.")
			continue
		}
		switch choice {
		case 0:
			return
		case 1:
			runRace(scanner)
		case 2:
			runApartments(scanner)
		case 3:
			runPhilosophers(scanner)
		default:
			fmt.Println("Нет такого пункта меню.")
		}
	}
}
