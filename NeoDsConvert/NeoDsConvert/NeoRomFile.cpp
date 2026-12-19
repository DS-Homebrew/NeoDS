#include "default.h"
#include "NeoRom.h"
#include "NeoGame.h"
#include "NeoRomFile.h"
#include "neogeo.h"
#include <vector>
#include <stdio.h>
#include <string.h>

NeoRomFile::NeoRomFile()
{
	mRomFile = NULL;
	mActive = 0;
	mParent = 0;
}

bool NeoRomFile::open(NeoGame* pGame)
{
	char szFileName[1024] = "";
	strcat(szFileName, pGame->getBaseName());
	strcat(szFileName, ".zip");

	mRomFile = unzOpen(szFileName);
	if(mRomFile == 0) return false;
	
	mParent = 0;
	mActive = 0;
	if(pGame->getDriver()->parent[0] != '0') {
		NeoGame* pParentGame = NeoGame::find(pGame->getDriver()->parent);
		if(pParentGame) {
			mParent = new NeoRomFile();
			if(!mParent->open(pParentGame)) {
				printf("Failed to open parent: %s\n", pGame->getDriver()->parent);
				return false;
			}
		} else {
			printf("Can't find parent: %s\n", pGame->getDriver()->parent);
			return false;
		}
	}
	
	return true;
}

bool NeoRomFile::tryLocateInChain(const char* szName)
{
	NeoRomFile* pFile = this;
	while(pFile) {
		if(unzLocateFile(pFile->mRomFile, szName, 0) == UNZ_OK) {
			if(unzOpenCurrentFile(pFile->mRomFile) != UNZ_OK) {
				return false;
			}
			mActive = pFile;
			return true;
		}
		pFile = pFile->mParent;
	}
	return false;
}

bool NeoRomFile::openSection(const char* szSectionName)
{
	// 1. Primary lookup: exact legacy MAME filename across child and parent zips
	if(tryLocateInChain(szSectionName)) {
		return true;
	}

	// 2. Fallback lookup for modern MAME / Humble Bundle ROM filenames
	char szAltName[256];
	size_t len = strlen(szSectionName);
	if(len < sizeof(szAltName)) {
		if(strcmp(szSectionName, "sfix.sfx") == 0) {
			if(tryLocateInChain("sfix.sfix")) {
				return true;
			}
		} else if(len > 7 && strcmp(szSectionName + len - 4, ".bin") == 0) {
			// Map e.g. "202-p1.bin" -> "202-p1.p1" or "202-c1.bin" -> "202-c1.c1"
			const char* pSep = strrchr(szSectionName, '-');
			const char* pUnderscore = strrchr(szSectionName, '_');
			if(pUnderscore && (!pSep || pUnderscore > pSep)) {
				pSep = pUnderscore;
			}
			if(pSep && (szSectionName + len - 4 - pSep) >= 3) {
				size_t stemLen = len - 4;
				memcpy(szAltName, szSectionName, stemLen);
				szAltName[stemLen] = '.';
				size_t tagLen = (szSectionName + stemLen) - (pSep + 1);
				if(stemLen + 1 + tagLen < sizeof(szAltName)) {
					memcpy(szAltName + stemLen + 1, pSep + 1, tagLen);
					szAltName[stemLen + 1 + tagLen] = '\0';
					if(tryLocateInChain(szAltName)) {
						return true;
					}
				}
			}
		}
	}

	return false;
}

int NeoRomFile::readSection(void* buffer, int length)
{
	return unzReadCurrentFile(mActive->mRomFile, buffer, length);
}

void NeoRomFile::closeSection()
{
	if(mActive) {
		unzCloseCurrentFile(mActive->mRomFile);
		mActive = NULL;
	}
}

NeoRomFile::~NeoRomFile()
{
	closeSection();
	if(mRomFile) {
		unzClose(mRomFile);
	}
	if(mParent) {
		delete mParent;
	}
}
