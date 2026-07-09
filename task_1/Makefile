CXX := g++
CXXFLAGS := -std=c++20 -Wall -Wextra -O2

TARGET := graph

# Исходники и объектные файлы
SRCS := main.cpp Graph.cpp
OBJS := $(SRCS:.cpp=.o)

all: $(TARGET)

# Линковка объектных файлов в исполняемый файл
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJS)

%.o: %.cpp Graph.hpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Запуск программы
run: $(TARGET)
ifdef INPUT
	./$(TARGET) < $(INPUT)
else
	./$(TARGET)
endif

# Запуск с valgrind
VALGRIND_FLAGS := --leak-check=full --show-leak-kinds=all --track-origins=yes --error-exitcode=1
run-valgrind: $(TARGET)
ifdef INPUT
	valgrind $(VALGRIND_FLAGS) ./$(TARGET) < $(INPUT)
else
	valgrind $(VALGRIND_FLAGS) ./$(TARGET)
endif

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all run run-valgrind clean
