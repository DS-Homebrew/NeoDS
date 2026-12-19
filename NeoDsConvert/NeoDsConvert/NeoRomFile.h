#ifndef _NEOROMFILE_H
#define _NEOROMFILE_H

#include "unzip.h"

class NeoGame;

class NeoRomFile
{
private:
	unzFile mRomFile;
	NeoRomFile* mParent;
	NeoRomFile* mActive;

	bool tryLocateInChain(const char* szName);

public:
	NeoRomFile();
	~NeoRomFile();

	bool open(NeoGame* pGame);

	bool openSection(const char* szSectionName);
	int readSection(void* buffer, int length);
	void closeSection();
};

#endif
