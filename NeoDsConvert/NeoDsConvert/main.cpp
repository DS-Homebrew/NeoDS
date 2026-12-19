#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "default.h"
#include "unzip.h"
#include "NeoGame.h"
#include "NeoRom.h"

static void printUsage(const char* prog)
{
	fprintf(stderr, "Usage: %s [-bios<N>] [gamename]\n", prog);
	fprintf(stderr, "  -bios<N>   Select BIOS index from neogeo.zip (default: 0)\n");
	fprintf(stderr, "  gamename   Convert a single Neo Geo driver (omit to convert all .zip files in current directory)\n");
}

int main(int argc, const char* argv[])
{
	const char* szGame = 0;

	for(int i = 1; i < argc; i++) {
		const char* szArg = argv[i];
		if(strcmp(szArg, "-h") == 0 || strcmp(szArg, "--help") == 0) {
			printUsage(argv[0]);
			return 0;
		} else if(strncmp(szArg, "-bios", 5) == 0) {
			int bios = atoi(szArg + 5);
			NeoRom::setBios(bios);
		} else if(szArg[0] == '-') {
			fprintf(stderr, "Error: Unknown option '%s'\n", szArg);
			printUsage(argv[0]);
			return -1;
		} else if(szGame != 0) {
			fprintf(stderr, "Error: Unexpected extra argument '%s'\n", szArg);
			printUsage(argv[0]);
			return -1;
		} else {
			szGame = szArg;
		}
	}

	bool ok = false;

	if(szGame) {
		ok = NeoGame::load(szGame);
		if(!ok) {
			fprintf(stderr, "Error: Failed to convert '%s' (verify driver name, '%s.zip', and 'neogeo.zip' in current directory).\n", szGame, szGame);
		}
	} else {
		ok = NeoGame::loadAll();
		if(!ok) {
			fprintf(stderr, "Error: Failed to convert ROMs in current directory (verify supported .zip sets and 'neogeo.zip' are present).\n");
		}
	}
	if(ok) {
		return 0;
	}
	return -1;
}
