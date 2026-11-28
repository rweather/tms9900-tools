
.PHONY: all clean run runv

CFLAGS = -Wall -Wextra -g

OBJECTS = \
	tms9900-main.o \
	tms9900-exec.o \
	tms9900-opcodes.o \
	tms9900-state.o
TARGET = tms9900-emulator

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(LDFLAGS) -o $(TARGET) $(OBJECTS)

tms9900-main.o: tms9900-main.c tms9900-opcodes.h tms9900-state.h
	$(CC) $(CFLAGS) -o tms9900-main.o -c tms9900-main.c

tms9900-exec.o: tms9900-exec.c tms9900-opcodes.h tms9900-state.h
	$(CC) $(CFLAGS) -o tms9900-exec.o -c tms9900-exec.c

tms9900-opcodes.o: tms9900-opcodes.c tms9900-opcodes.h
	$(CC) $(CFLAGS) -o tms9900-opcodes.o -c tms9900-opcodes.c

tms9900-state.o: tms9900-state.c tms9900-opcodes.h tms9900-state.h
	$(CC) $(CFLAGS) -o tms9900-state.o -c tms9900-state.c

clean:
	rm -f $(TARGET) $(OBJECTS)

run:
	./$(TARGET) ../uemon/uemon.bin

runv:
	./$(TARGET) -v ../uemon/uemon.bin
