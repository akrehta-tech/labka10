CC = gcc
CFLAGS = -Wall -Wextra -Iyoya -fexec-charset=UTF-8

SRC = chirik/main.c chirik/parser.c chirik/analythics.c chirik/ui.c
TARGET = app.exe

all: $(TARGET)

$(TARGET): $(SRC)
    $(CC) $(CFLAGS) $(SRC) -o $(TARGET)

clean:
    del /Q $(TARGET) 2>null || exit 0