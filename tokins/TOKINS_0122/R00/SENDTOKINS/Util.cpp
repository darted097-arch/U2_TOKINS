#include "stdafx.h"
#include "windows.h"
#include "Util.h"


CUtil::CUtil(void)
{
}

CUtil::~CUtil(void)
{
}

char *CUtil::getCurDateTimeStr ()
{
	struct tm tms;
	struct _timeb time;

	_ftime (&time);
	tms = *localtime (&time.time);

	static char buf[256];
	sprintf (buf, "%02d/%02d %02d:%02d:%02d.%03d", tms.tm_mon+1, tms.tm_mday, tms.tm_hour, tms.tm_min, tms.tm_sec, time.millitm);
	return (buf);
}

void CUtil::writeLog(const char* format, ...)
{
	char		fName[50];
	ofstream	eventFile;

	CTime time =CTime::GetCurrentTime();
	CString folderName = "D:\\ERDS EVENT LOG";
	CString fileName = time.Format("%Y%m%d");
	CFileFind fd;
	if(fd.FindFile(folderName) == 0){	//"D:\ERDS LOG\" 弃歹 积己
		CreateDirectory(folderName, NULL);
	}
	CString strFilePath = folderName + "\\" + fileName + ".txt";
	//CString strFileTime = time.Format("%Y%m%d%H%M%S");//timestamp
	//CString strFilePath = strFileName + strFileTime + ".log";

	//历厘 颇老 积己
	CFile file;
	if(fd.FindFile(strFilePath)==false){	//颇老捞 绝栏搁 货肺 积己	
		eventFile.open (strFilePath, ios::app);
		if (! eventFile.is_open()) {
			eventFile.open (strFilePath);
			if (! eventFile.is_open()){
				return;
			}
		}
		eventFile.close();
	}

	char		msg[256];
	eventFile.open (strFilePath, ios::app);
	
	va_list argptr;
	va_start(argptr, format);
	vsprintf(msg, format, argptr);
	va_end(argptr);

	eventFile << "[" << getCurDateTimeStr() << "] "<< msg << endl;
	eventFile.close();

	return;
}