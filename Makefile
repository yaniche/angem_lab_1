geometry_lab: main.o fill.o lines.o out.o tests.o presets.o
	gcc main.o fill.o lines.o out.o tests.o presets.o -o geometry_lab -lm

main.o: main.c fill.h tests.h presets.h
	gcc main.c -c

fill.o: fill.c fill.h
	gcc fill.c -c

lines.o: lines.c fill.h
	gcc lines.c -c

out.o: out.c fill.h
	gcc out.c -c

tests.o: tests.c tests.h fill.h
	gcc tests.c -c

presets.o: presets.c presets.h fill.h
	gcc presets.c -c

run: geometry_lab
	./geometry_lab

clean:
	rm -f main.o fill.o lines.o out.o tests.o presets.o geometry_lab
