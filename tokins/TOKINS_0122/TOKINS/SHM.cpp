#include	"windows.h"
#include	"stdafx.h"
#include	"SHM.h"
#include	"Util.h"

//#pragma comment(lib, "user32.lib")


CSHM::CSHM()
{
	hMapFile = NULL;
	pBuf = NULL;
}

LPTSTR CSHM::Open(wchar_t *shmName_new, int size)
{
	SECURITY_DESCRIPTOR sd;
	SECURITY_ATTRIBUTES sa;
	SECURITY_ATTRIBUTES* pSecurityAttributes = &sa;

	CUtil::writeLog("[%s] GetSecurityDescriptor(,,) start", __FUNCTION__);
	if (!GetSecurityDescriptor(sd, sa))
	{		
		CUtil::writeLog("[%s] failed to get security descriptor", __FUNCTION__);
		pSecurityAttributes = NULL;
	}

	CUtil::writeLog("[%s] OpenFileMapping(,,) start", __FUNCTION__);
	hMapFile = OpenFileMappingW(FILE_MAP_ALL_ACCESS, FALSE, (LPCWSTR)shmName_new);
	//hMapFile = OpenFileMapping(FILE_MAP_ALL_ACCESS, FALSE, (LPCSTR)shmName_new);

	if (hMapFile == NULL) {
		CUtil::writeLog("[%s] OpenFileMapping(,,) error (%d)", __FUNCTION__, GetLastError());
		CUtil::writeLog("[%s] CreateFileMapping(,,) start", __FUNCTION__);

		hMapFile = CreateFileMappingW(
			INVALID_HANDLE_VALUE,    // use paging file
			pSecurityAttributes,     // default security
			PAGE_READWRITE,          // read/write access
			0,                       // maximum object size (high-order DWORD)
			size,					 // maximum object size (low-order DWORD)
			(LPCWSTR)shmName_new);   // name of mapping object
			//(LPCSTR)shmName_new);   // name of mapping object

		if (hMapFile == NULL) {
			CUtil::writeLog("[%s] CreateFileMapping(,,) error (%d)", __FUNCTION__, GetLastError());
			CUtil::writeLog("[%s] fail", __FUNCTION__);
			return NULL;
		}
	}
	else {
		CUtil::writeLog("[%s] OpenFileMapping(,,) OK !", __FUNCTION__);
	}

	CUtil::writeLog("[%s] MapViewOfFile(,,) start", __FUNCTION__); 
	pBuf = (LPTSTR) MapViewOfFile(hMapFile,   // handle to map object
        FILE_MAP_ALL_ACCESS, // read/write permission
        0,
        0,
        size);

    if (pBuf == NULL)
    {
		CUtil::writeLog("[%s] MapViewOfFile(,,) error (%d)", __FUNCTION__, GetLastError());
		CUtil::writeLog("[%s] fail", __FUNCTION__);

        CloseHandle(hMapFile);
        return NULL;
    }
	CUtil::writeLog("[%s] OK !", __FUNCTION__);
	return pBuf;
}

CSHM::~CSHM(void)
{
	if (pBuf != NULL) {
		UnmapViewOfFile(pBuf);
		pBuf = NULL;
	}
	if (hMapFile != NULL) {
		CloseHandle(hMapFile);
		hMapFile = NULL;
	}
}
void CSHM::Close()
{
	if (pBuf != NULL) {
		UnmapViewOfFile(pBuf);
		pBuf = NULL;
	}
	if (hMapFile != NULL) {
		CloseHandle(hMapFile);
		hMapFile = NULL;
	}
}

bool CSHM::GetSecurityDescriptor(SECURITY_DESCRIPTOR& sd, SECURITY_ATTRIBUTES& sa)
{
	if (!::InitializeSecurityDescriptor(&sd, SECURITY_DESCRIPTOR_REVISION))
		return false;
 
	if (!::SetSecurityDescriptorDacl(&sd, TRUE, (PACL) NULL, FALSE))
		return false;
 
	sa.nLength = sizeof(SECURITY_ATTRIBUTES);
	sa.bInheritHandle = TRUE;
	sa.lpSecurityDescriptor = &sd;
 
	return true;
}

