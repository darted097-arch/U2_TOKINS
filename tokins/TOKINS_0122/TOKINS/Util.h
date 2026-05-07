#pragma once

#include <fstream>
#include <sys/timeb.h>
#include <time.h>

using namespace std;

class CUtil
{
public:
	CUtil(void);
	~CUtil(void);

static void writeLog(const char* format, ...);
static char * getCurDateTimeStr();
static void CreateFolder(CString csPath);
};
