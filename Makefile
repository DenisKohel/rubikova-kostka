compile:
ifeq ($(OS),Windows_NT)
	g++ -o main.exe main.cpp ./raylibWin/lib/libraylib.a -lgdi32 -lwinmm -lopengl32 -luser32 -lshell32
else
	g++ -o main main.cpp ./raylib/lib/libraylib.a
endif

compile-linux:
	g++ -o main main.cpp ./raylib/lib/libraylib.a -lGL -lm -lpthread -ldl -lrt -lX11

compile-windows:
	g++ -o main.exe main.cpp ./raylibWin/lib/libraylib.a -lgdi32 -lwinmm -lopengl32 -luser32 -lshell32

run:
ifeq ($(OS),Windows_NT)
	if exist main.exe (.\main.exe) else (echo No Windows executable found. Run 'make compile-windows' first.)
else
	if [ -f main ]; then ./main; else echo "No Linux executable found. Run 'make compile-linux' first."; fi
endif

clean:
	rm -f main main.exe

.PHONY: compile compile-linux compile-windows run clean