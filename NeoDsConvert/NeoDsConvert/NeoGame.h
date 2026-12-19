#ifndef _NEO_GAME_H
#define _NEO_GAME_H

#include "romload.h"

enum NeoVariantKind {
	NEOVAR_PRIMARY,
	NEOVAR_UNCENSORED,
	NEOVAR_REGIONAL_AES,
	NEOVAR_PROTOTYPE,
	NEOVAR_BOOTLEG,
	NEOVAR_DECRYPTED,
	NEOVAR_REVISION_ALT
};

class NeoGame {
public:
	NeoGame(const char* szName, const game_driver* pDriver);
	const game_driver* getDriver() { return mDriver; }
	const char* getName() { return mName; }
	const char* getBaseName();
	NeoVariantKind getVariantKind();
	const char* getVariantLabel();

	static bool load(const char* szName);
	static bool loadAll(int filterMode = 0);
	static void listAll(int filterMode = 0);
	static NeoGame* find(const char* szName);
private:
	const char* mName;
	char mBaseName[32];
	const game_driver* mDriver;
	NeoGame* mNext;

	static NeoGame* smListHead;
};

#endif
