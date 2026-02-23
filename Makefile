CC := gcc
CCFLAGS := -Wall
LDFLAGS := -fvisibility=hidden -Bsymbolic
EXEC_FILE := chompailer

SRC_LOCATION := ./src
BUILD_LOCATION := ./build
TEST_LOCATION := ./test

SRCS := $(wildcard $(SRC_LOCATION)/*.c)
OBJS := $(patsubst $(SRC_LOCATION)/%.c,$(BUILD_LOCATION)/%.o,$(SRCS))

build: $(OBJS)
	$(CC) $(LDFLAGS) $(OBJS) -o $(EXEC_FILE)

test: build
	@for testfile in $(wildcard $(TEST_LOCATION)/*); do \
		./$(EXEC_FILE) $$testfile $$testfile.out; \
	done

release: CCFLAGS += -O2 -mavx2 -march=native -flto
release: LDFLAGS += -flto
release: build

gdb: CCFLAGS += -g -ggdb3 -D DEBUG -flto
gdb: build

debug: CCFLAGS += -g -ggdb3 -fsanitize=address -fno-omit-frame-pointer -static-libstdc++ -lrt -D DEBUG
debug: LDFLAGS += -fsanitize=address
debug: build

$(BUILD_LOCATION)/%.o: $(SRC_LOCATION)/%.c
	$(CC) $(CCFLAGS) -c $< -o $@

.PHONY: clean
clean:
	rm -f $(BUILD_LOCATION)/* $(SRC_LOCATION)/*.gch
