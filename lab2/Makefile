CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2
LDFLAGS = -lm
PTHREAD_FLAGS = -pthread

all: sequential parallel

sequential: sequential.c
	$(CC) $(CFLAGS) -o sequential sequential.c $(LDFLAGS)

parallel: parallel.c
	$(CC) $(CFLAGS) -o parallel parallel.c $(PTHREAD_FLAGS) $(LDFLAGS)

test: all
	@echo "=== Тестирование последовательной версии ==="
	./sequential 50
	@echo ""
	@echo "=== Тестирование параллельной версии ==="
	./parallel 50 4

performance: all
	@echo "=== Исследование производительности ==="
	@echo "Количество точек: 150"
	@echo "Последовательная версия:"
	@./sequential 150 | grep "Execution time"
	@echo ""
	@echo "Параллельная версия с разным количеством потоков:"
	@for threads in 1 2 4; do \
		echo "Потоков: $$threads"; \
		./parallel 150 $$threads | grep "Execution time"; \
	done

clean:
	rm -f sequential parallel

.PHONY: all test performance benchmark clean help