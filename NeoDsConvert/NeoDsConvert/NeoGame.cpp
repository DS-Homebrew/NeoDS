#include "default.h"
#include "NeoRom.h"
#include "NeoRomFile.h"
#include "NeoGame.h"
#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <set>
#include <string>

NeoGame* NeoGame::smListHead = 0;

static bool containsIgnoreCase(const char* haystack, const char* needle)
{
	if(!haystack || !needle) return false;
	std::string h(haystack), n(needle);
	for(size_t i = 0; i < h.size(); i++) h[i] = (char)tolower((unsigned char)h[i]);
	for(size_t i = 0; i < n.size(); i++) n[i] = (char)tolower((unsigned char)n[i]);
	return h.find(n) != std::string::npos;
}

NeoGame::NeoGame(const char* szName, const game_driver* pDriver)
{
	mName = szName;
	strncpy(mBaseName, szName, sizeof(mBaseName) - 1);
	mBaseName[sizeof(mBaseName) - 1] = '\0';
	// Strip any modern MAME revision suffix (_m<digits> or _rev<digits>, e.g. _m289, _m295)
	char* tagM = strrchr(mBaseName, '_');
	if(tagM && tagM > mBaseName) {
		if(tagM[1] == 'm' && isdigit((unsigned char)tagM[2])) {
			bool allDigits = true;
			for(const char* p = tagM + 2; *p; ++p) {
				if(!isdigit((unsigned char)*p)) { allDigits = false; break; }
			}
			if(allDigits) *tagM = '\0';
		} else if(strncmp(tagM, "_rev", 4) == 0 && isdigit((unsigned char)tagM[4])) {
			bool allDigits = true;
			for(const char* p = tagM + 4; *p; ++p) {
				if(!isdigit((unsigned char)*p)) { allDigits = false; break; }
			}
			if(allDigits) *tagM = '\0';
		}
	}
	mDriver = pDriver;
	mNext = smListHead;
	smListHead = this;
}

const char* NeoGame::getBaseName()
{
	return mBaseName;
}

NeoVariantKind NeoGame::getVariantKind()
{
	if(!mDriver || !mDriver->parent || strcmp(mDriver->parent, "neogeo") == 0 || mDriver->parent[0] == '0') {
		return NEOVAR_PRIMARY;
	}
	const char* desc = mDriver->description ? mDriver->description : "";
	if(containsIgnoreCase(desc, "uncensored")) {
		return NEOVAR_UNCENSORED;
	}
	if(containsIgnoreCase(desc, "bootleg") || containsIgnoreCase(desc, "hack") || containsIgnoreCase(desc, "plus")) {
		return NEOVAR_BOOTLEG;
	}
	if(containsIgnoreCase(desc, "prototype") || containsIgnoreCase(desc, "sample") || containsIgnoreCase(desc, "location test")) {
		return NEOVAR_PROTOTYPE;
	}
	if(containsIgnoreCase(desc, "decrypted")) {
		return NEOVAR_DECRYPTED;
	}
	if(containsIgnoreCase(desc, "(japan") || containsIgnoreCase(desc, "(korea") ||
	   containsIgnoreCase(desc, "(us") || containsIgnoreCase(desc, "(euro") ||
	   containsIgnoreCase(desc, "(asia") || containsIgnoreCase(desc, "(aes") ||
	   containsIgnoreCase(desc, "aes)") || containsIgnoreCase(desc, "home")) {
		return NEOVAR_REGIONAL_AES;
	}
	return NEOVAR_REVISION_ALT;
}

const char* NeoGame::getVariantLabel()
{
	switch(getVariantKind()) {
		case NEOVAR_PRIMARY:      return "Primary";
		case NEOVAR_UNCENSORED:   return "Uncensored";
		case NEOVAR_REGIONAL_AES: return "Regional/AES";
		case NEOVAR_PROTOTYPE:    return "Prototype";
		case NEOVAR_BOOTLEG:      return "Bootleg";
		case NEOVAR_DECRYPTED:    return "Decrypted";
		default:                  return "Revision/Alt";
	}
}

NeoGame* NeoGame::find(const char* szName)
{
	NeoGame* pGame = smListHead;
	while(pGame) {
		if(strcmp(pGame->mName, szName) == 0) {
			return pGame;
		}
		pGame = pGame->mNext;
	}
	return 0;
}

static bool zipExistsForBase(const char* baseName)
{
	char szFile[1024];
	snprintf(szFile, sizeof(szFile), "%s.zip", baseName);
	FILE* f = fopen(szFile, "rb");
	if(f) {
		fclose(f);
		return true;
	}
	return false;
}

static bool shouldSkipVariant(NeoGame* pGame, int filterMode)
{
	if(filterMode == 0) return false;
	NeoVariantKind kind = pGame->getVariantKind();
	const char* parent = pGame->getDriver()->parent;
	if(!zipExistsForBase(parent)) return false;

	if(filterMode == 1) {
		return (kind != NEOVAR_PRIMARY &&
		        kind != NEOVAR_UNCENSORED &&
		        kind != NEOVAR_REGIONAL_AES);
	} else if(filterMode == 2) {
		return (kind != NEOVAR_PRIMARY);
	} else if(filterMode == 3) {
		return (kind != NEOVAR_PRIMARY &&
		        kind != NEOVAR_UNCENSORED);
	}
	return false;
}

void NeoGame::listAll(int filterMode)
{
	std::set<std::string> seen;
	int totalCount = 0;
	int convertCount = 0;
	int skipCount = 0;
	NeoGame* pGame = smListHead;
	while(pGame) {
		if(strcmp(pGame->getName(), pGame->getBaseName()) == 0 && seen.find(pGame->getBaseName()) == seen.end()) {
			if(zipExistsForBase(pGame->getBaseName())) {
				seen.insert(pGame->getBaseName());
				totalCount++;
				bool skip = shouldSkipVariant(pGame, filterMode);
				if(skip) skipCount++;
				else convertCount++;

				const char* actionTag = (filterMode == 0) ? "" : (skip ? "[SKIP]    " : "[CONVERT] ");
				NeoVariantKind kind = pGame->getVariantKind();
				if(kind == NEOVAR_PRIMARY) {
					printf("%s%-12s | %-13s | %s\n", actionTag, pGame->getBaseName(), pGame->getVariantLabel(), pGame->getDriver()->description);
				} else {
					printf("%s%-12s | %-13s (of %s) | %s\n", actionTag, pGame->getBaseName(), pGame->getVariantLabel(), pGame->getDriver()->parent, pGame->getDriver()->description);
				}
			}
		}
		pGame = pGame->mNext;
	}
	if(filterMode == 0) {
		printf("\nDetected %d matching Neo Geo ROM archives in current directory.\n", totalCount);
	} else {
		printf("\nDetected %d matching Neo Geo ROM archives (%d to convert, %d skipped).\n", totalCount, convertCount, skipCount);
	}
}

bool NeoGame::loadAll(int filterMode)
{
	bool loaded = false;
	std::set<std::string> converted;

	// Pass 1: Primary drivers (legacy MAME 0.118 + new MAME 0.289 drivers)
	NeoGame* pGame = smListHead;
	while(pGame) {
		if(strcmp(pGame->getName(), pGame->getBaseName()) == 0) {
			NeoVariantKind kind = pGame->getVariantKind();
			if(shouldSkipVariant(pGame, filterMode)) {
				pGame = pGame->mNext;
				continue;
			}

			NeoRomFile file;
			if(file.open(pGame)) {
				if(kind == NEOVAR_PRIMARY) {
					printf("Converting %s [%s] - %s...\n", pGame->getBaseName(), pGame->getVariantLabel(), pGame->getDriver()->description);
				} else {
					printf("Converting %s [%s of %s] - %s...\n", pGame->getBaseName(), pGame->getVariantLabel(), pGame->getDriver()->parent, pGame->getDriver()->description);
				}
				NeoRom rom;
				if(rom.load(pGame, file)) {
					loaded = true;
					converted.insert(pGame->getBaseName());
				}
			}
		}
		pGame = pGame->mNext;
	}

	// Pass 2: MAME 0.289 ROM-variant definitions for any archive that didn't match Pass 1
	pGame = smListHead;
	while(pGame) {
		if(strcmp(pGame->getName(), pGame->getBaseName()) != 0 &&
		   converted.find(pGame->getBaseName()) == converted.end()) {
			NeoVariantKind kind = pGame->getVariantKind();
			if(shouldSkipVariant(pGame, filterMode)) {
				pGame = pGame->mNext;
				continue;
			}

			NeoRomFile file;
			if(file.open(pGame)) {
				printf("Converting %s [Modern MAME | %s] - %s...\n", pGame->getBaseName(), pGame->getVariantLabel(), pGame->getDriver()->description);
				NeoRom rom;
				if(rom.load(pGame, file)) {
					loaded = true;
					converted.insert(pGame->getBaseName());
				}
			}
		}
		pGame = pGame->mNext;
	}

	return loaded;
}

bool NeoGame::load(const char* szName)
{
	NeoGame* pGame = find(szName);
	if(pGame) {
		NeoRomFile file;
		if(file.open(pGame)) {
			NeoRom rom;
			if(rom.load(pGame, file)) {
				return true;
			}
		}
	}

	// Fallback: try MAME 0.289 variant (<szName>_m289) using the exact same <szName>.zip
	char szAlt[64];
	snprintf(szAlt, sizeof(szAlt), "%s_m289", szName);
	NeoGame* pAlt = find(szAlt);
	if(pAlt) {
		NeoRomFile file;
		if(file.open(pAlt)) {
			NeoRom rom;
			if(rom.load(pAlt, file)) {
				return true;
			}
		}
	}

	return false;
}
