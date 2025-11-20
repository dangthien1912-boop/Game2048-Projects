all:
	g++ -I src/include -L src/lib main.cpp amthanh.cpp -o Game2048 -mwindows -lmingw32 -lSDL2main -lSDL2 -lSDL2_ttf -lSDL2_mixer