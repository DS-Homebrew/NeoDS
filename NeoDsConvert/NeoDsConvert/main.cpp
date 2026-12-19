#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "default.h"
#include "unzip.h"
#include "NeoGame.h"
#include "NeoRom.h"

int main(int argc, const char* argv[])
{
	const char* szGame = 0;
	bool listOnly = false;
	int filterMode = 0;

	for(int i = 1; i < argc; i++) {
		const char* szArg = argv[i];
		if(strncmp(szArg, "-bios", 5) == 0) {
			int bios = atoi(szArg + 5);
			NeoRom::setBios(bios);
		} else if(strcmp(szArg, "--list") == 0 || strcmp(szArg, "-list") == 0) {
			listOnly = true;
		} else if(strcmp(szArg, "--primary-only") == 0 || strcmp(szArg, "-primary-only") == 0) {
			filterMode = 1;
		} else if(strcmp(szArg, "--strict-primary") == 0 || strcmp(szArg, "--no-variants") == 0 || strcmp(szArg, "-no-variants") == 0) {
			filterMode = 2;
		} else if(strcmp(szArg, "--primary-uncensored") == 0 || strcmp(szArg, "-primary-uncensored") == 0) {
			filterMode = 3;
		} else if(strcmp(szArg, "--help") == 0 || strcmp(szArg, "-h") == 0) {
			printf("Usage: NeoDsConvert [options] [gamename]\n");
			printf("  -bios<N>         Select Neo Geo BIOS index (default 0)\n");
			printf("  --list           List detected Neo Geo ROMs and variant types without converting\n");
			printf("  --primary-only     Convert Primary, Uncensored, and Regional/AES releases; skip revisions/bootlegs when primary exists\n");
			printf("  --primary-uncensored Convert Primary and Uncensored sets (skip regional, AES, revision, and bootleg variants when primary exists)\n");
			printf("  --strict-primary     Convert only Primary sets (skip regional, AES, uncensored, revision, and bootleg variants when primary exists)\n");
			return 0;
		} else {
			szGame = szArg;
		}
	}

	if(listOnly) {
		NeoGame::listAll(filterMode);
		return 0;
	}

	bool ok = false;
	if(szGame) {
		ok = NeoGame::load(szGame);
	} else {
		ok = NeoGame::loadAll(filterMode);
	}
	return ok ? 0 : -1;
}
