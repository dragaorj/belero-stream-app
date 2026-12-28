// Quais vozes do modelo formam as seis de cada idioma: três de mulher e três de homem. Os números são os do modelo Kokoro; os pesos, em décimos.
static const Mistura MISTURAS[36] = {
	// português: Dora, Clara, Lia; Alex, Caio, Nico
	{42, 10, 42, 0}, {42, 3, 35, 7}, {42, 4, 2, 6}, {43, 10, 43, 0}, {43, 5, 13, 5}, {43, 4, 36, 6},
	// inglês
	{3, 10, 3, 0}, {2, 10, 2, 0}, {1, 10, 1, 0}, {16, 10, 16, 0}, {18, 10, 18, 0}, {14, 10, 14, 0},
	// espanhol
	{28, 10, 28, 0}, {28, 3, 35, 7}, {28, 4, 2, 6}, {29, 10, 29, 0}, {29, 5, 13, 5}, {29, 4, 36, 6},
	// francês: o modelo só tem uma voz francesa, de mulher
	{30, 10, 30, 0}, {30, 3, 35, 7}, {30, 4, 2, 6}, {43, 5, 16, 5}, {43, 5, 13, 5}, {43, 4, 36, 6},
	// italiano
	{35, 10, 35, 0}, {35, 4, 42, 6}, {35, 4, 2, 6}, {36, 10, 36, 0}, {36, 5, 13, 5}, {36, 4, 43, 6},
	// hindi
	{31, 10, 31, 0}, {32, 10, 32, 0}, {31, 4, 2, 6}, {33, 10, 33, 0}, {34, 10, 34, 0}, {33, 5, 13, 5}};
