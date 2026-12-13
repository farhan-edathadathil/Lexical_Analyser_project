lexical.exe : main.o analyse.o 
	gcc -o lexical.exe main.o analyse.o
main.o : main.c
	gcc -c main.c
aanalyse.o : analyse.c 
	gcc -c analyse.c 
clean :
	rm *.exe *.o