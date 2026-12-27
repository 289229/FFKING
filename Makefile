CC ?= gcc
CFLAGS ?= -std=c99 -g -Wall -O2
GUI_CFLAGS ?= -std=c99 -g -Wall -O2 -municode -mwindows

CORE_SRCS = data.c auth.c question.c exam.c score.c wrong.c admin.c
GUI_SRCS  = ui_main.c ui_util.c ui_login.c ui_exam.c ui_views.c ui_admin.c
CON_SRCS  = main.c $(CORE_SRCS)

GUI_TARGET = env_quiz_gui.exe
CON_TARGET = env_quiz_console.exe

all: $(GUI_TARGET) $(CON_TARGET)

gui: $(GUI_TARGET)

console: $(CON_TARGET)

$(GUI_TARGET): $(GUI_SRCS) $(CORE_SRCS) ui_util.h
	$(CC) $(GUI_CFLAGS) $(GUI_SRCS) $(CORE_SRCS) -lcomctl32 -o $@

$(CON_TARGET): $(CON_SRCS)
	$(CC) $(CFLAGS) $(CON_SRCS) -o $@

run: $(GUI_TARGET)
	./$(GUI_TARGET)

run-console: $(CON_TARGET)
	./$(CON_TARGET)

clean:
	rm -f $(GUI_TARGET) $(CON_TARGET) *.o

.PHONY: all gui console run run-console clean
