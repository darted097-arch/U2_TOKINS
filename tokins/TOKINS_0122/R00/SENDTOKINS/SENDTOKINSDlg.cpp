// TOKINSDlg.cpp : 구현 파일
//

#include "stdafx.h"
#include "TOKINS.h"
#include "TOKINSDlg.h"
#include "Util.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

typedef struct{
	int status;
	char data[2500];
	int length;
}ERDSDATA;
ERDSDATA ErdsData, *pErdsData;

SOCKET m_Socket;
SOCKET c_s = 0;
SOCKADDR_IN addr;

char sendip[15];
int sendport = 0;

CString strFolderPath;
CString strSendFolderPath;

// 응용 프로그램 정보에 사용되는 CAboutDlg 대화 상자입니다.

class CAboutDlg : public CDialog
{
public:
	CAboutDlg();

// 대화 상자 데이터입니다.
	enum { IDD = IDD_ABOUTBOX };

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV 지원입니다.

// 구현입니다.
protected:
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialog(CAboutDlg::IDD)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
END_MESSAGE_MAP()


// CTOKINSDlg 대화 상자




CTOKINSDlg::CTOKINSDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CTOKINSDlg::IDD, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
}

void CTOKINSDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CTOKINSDlg, CDialog)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	//}}AFX_MSG_MAP
	ON_WM_TIMER()
	ON_WM_CLOSE()
END_MESSAGE_MAP()


// CTOKINSDlg 메시지 처리기

BOOL CTOKINSDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	// 시스템 메뉴에 "정보..." 메뉴 항목을 추가합니다.

	// IDM_ABOUTBOX는 시스템 명령 범위에 있어야 합니다.
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != NULL)
	{
		CString strAboutMenu;
		strAboutMenu.LoadString(IDS_ABOUTBOX);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// 이 대화 상자의 아이콘을 설정합니다. 응용 프로그램의 주 창이 대화 상자가 아닐 경우에는
	//  프레임워크가 이 작업을 자동으로 수행합니다.
	SetIcon(m_hIcon, TRUE);			// 큰 아이콘을 설정합니다.
	SetIcon(m_hIcon, FALSE);		// 작은 아이콘을 설정합니다.

	// TODO: 여기에 추가 초기화 작업을 추가합니다.
	wchar_t *shm_name = L"Global\\ERDSDATA";
	pErdsData = (ERDSDATA *)simple_shm.Open(shm_name, sizeof(ERDSDATA));
	ErdsData.status = 0;
	strcpy(ErdsData.data, "\0");
	ErdsData.length = 0;

	getSetting();
	StartTCP();

	return TRUE;  // 포커스를 컨트롤에 설정하지 않으면 TRUE를 반환합니다.
}

void CTOKINSDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialog::OnSysCommand(nID, lParam);
	}
}

// 대화 상자에 최소화 단추를 추가할 경우 아이콘을 그리려면
//  아래 코드가 필요합니다. 문서/뷰 모델을 사용하는 MFC 응용 프로그램의 경우에는
//  프레임워크에서 이 작업을 자동으로 수행합니다.

void CTOKINSDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // 그리기를 위한 디바이스 컨텍스트

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// 클라이언트 사각형에서 아이콘을 가운데에 맞춥니다.
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// 아이콘을 그립니다.
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialog::OnPaint();
	}
}

// 사용자가 최소화된 창을 끄는 동안에 커서가 표시되도록 시스템에서
//  이 함수를 호출합니다.
HCURSOR CTOKINSDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

void CTOKINSDlg::getSetting()
{
	char t_line[150];
	char str[50];
	char *pdest;
	int result;

	char com[10];
	char baudrate[10];
	char parity[5];
	char databit[2];
	char stopbit[2];

	//CString strSetting;

	ifstream infile;
	infile.open("D:\\ERDS_SETTING.ini", ifstream::in);
	if (! infile.is_open())
	{
		// Error on opening file
		CUtil::writeLog("[%s] Fail ini \n", __FUNCTION__);
		return;
	}
	else
	{
		// do while end of file or end of test
		while(! infile.eof() )
		{
			memset(t_line, 0, sizeof(t_line));
			// read line 
			infile.getline(t_line, 80);

			if( t_line == NULL)
			{
				return;	
			}
	
			if( (t_line[0] != '#') & (t_line[0] != 0) )
			{
				sscanf(t_line, "%s", str);
				if((strcmp(str, "SEND_IP_ADDRESS") == 0))
				{
					pdest = strchr(t_line, '=');
					result = pdest - t_line + 1;
					sscanf(t_line + result, "%s", sendip);
				}
				else if((strcmp(str, "SEND_PORT_NUMBER") == 0))
				{
					pdest = strchr(t_line, '=');
					result = pdest - t_line + 1;
					sscanf(t_line + result, "%d", &sendport);
				}
				else if (strcmp(str, "RECV_FOLDER_PATH") == 0)
				{
					pdest = strchr(t_line, '=');
					result = pdest - t_line + 1;
					while (t_line[result] == ' ')	
					{
						result++;
						strFolderPath = t_line + result;
						strFolderPath.Replace(_T("\""), _T(""));
					}
					//sscanf(t_line + result, "%s", folderPath);
				}
				else if (strcmp(str, "SEND_FOLDER_PATH") == 0)
				{
					pdest = strchr(t_line, '=');
					result = pdest - t_line + 1;
					while (t_line[result] == ' ')	
					{
						result++;
						strSendFolderPath = t_line + result;
						strSendFolderPath.Replace(_T("\""), _T(""));
					}
					//sscanf(t_line + result, "%s", folderPath);
				}
			}
		}
	}
}

void CTOKINSDlg::StartTCP()
{
	//****************************************************
	// TCP/IP 소켓 생성
	//****************************************************
	WSADATA wsadata;
	if( WSAStartup( MAKEWORD( 2, 2 ), &wsadata ) != 0 ) {
		CUtil::writeLog("[%s] Fail Initialize socket", __FUNCTION__);
		return; 
	}
	//----------------------------------------------------------

	m_Socket = socket( AF_INET, SOCK_STREAM, IPPROTO_TCP );

	if( m_Socket == SOCKET_ERROR ) {
		CUtil::writeLog("[%s] Fail Create Socket", __FUNCTION__);
		return ; 
	}

	//SOCKADDR_IN addr;
	addr.sin_family   = AF_INET;
	addr.sin_port   = htons(sendport);
	//addr.sin_addr.s_addr = INADDR_ANY;
	addr.sin_addr.s_addr = inet_addr(sendip);

	/*ULONG nonBlk = TRUE;
	struct  timeval     timevalue;

	ioctlsocket( m_Socket, FIONBIO, &nonBlk );

	connect ( m_Socket, (struct sockaddr *)&addr, sizeof(addr));

	FD_ZERO( &fdset );
	FD_SET( sockhd, &fdset );
	timevalue.tv_sec = 4;
	timevalue.tv_usec = 0;

	::select( sockhd+1, NULL, &fdset, NULL, &timevalue );
	if ( !FD_ISSET( sockhd, &fdset ) )
	{
		MessageBox( NULL, "connect() Error", "Error", MB_OK );
		closesocket( sockhd );
		WSACleanup();
		sockhd = NULL;
		return;
	}*/


	connect(m_Socket, (SOCKADDR *)&addr, sizeof(addr));
	GetDlgItem(IDC_Status)->SetWindowText("Connected!");

	SetTimer(1, 5000, NULL);

	//if( bind( m_Socket, (SOCKADDR*)&addr, sizeof( addr ) ) == -1 ) {
	//	CUtil::writeLog("[%s] Fail Binding Socket", __FUNCTION__);
	//	return ; 
	//}

	//if( listen( m_Socket, 1 ) == -1 ) { //최대 접속 수 설정
	//	CUtil::writeLog("[%s] Fail Listen", __FUNCTION__);
	//	return ; 
	//}

	//while( 1 ) {
	//	int size = sizeof( addr );
	//	if(c_s == 0){
	//		c_s = accept( m_Socket, (SOCKADDR*)&addr, &size );
	//	}

	//	if(c_s == INVALID_SOCKET)
	//	{
	//		printf("접속 승인 실패, 에러 코드 = %d \n",WSAGetLastError());
	//		closesocket(m_Socket);
	//		WSACleanup();
	//		//m_KStatus.SetWindowTextA("Disconnected!");
	//		GetDlgItem(IDC_Status)->SetWindowText("Disconnected!");
	//		return;
	//	}
	//	//m_KStatus.SetWindowTextA("Connected!");
	//	GetDlgItem(IDC_Status)->SetWindowText("Connected!");

	//SetTimer(1, 5000, NULL);

		//CloseHandle( CreateThread( 0, 0, TOKINS(sendData, sendData.GetLength()), (void*)c_s,0, 0 ) );
	//} // while( 1 )

	//closesocket( m_Socket );
	////----------------------------------------------------------
	//WSACleanup();

	//if(WSACleanup() != 0)
	//{
	//	printf("WSACleanup 실패, 에러 코드 = %u \n",WSAGetLastError());
	//	return;
	//}
}

void CTOKINSDlg::OnTimer(UINT_PTR nIDEvent)
{
	// TODO: 여기에 메시지 처리기 코드를 추가 및/또는 기본값을 호출합니다.
	//char *chData = "";
	memcpy((char *)&ErdsData, pErdsData, sizeof(ERDSDATA));

	if(ErdsData.status == 1){
		send(m_Socket, ErdsData.data, ErdsData.length, 0);
		CTime time =CTime::GetCurrentTime();		
		CString strTime = time.Format("%Y-%m-%d %H:%M:%S");//timestamp
		GetDlgItem(IDC_SendTime)->SetWindowText(strTime);
		WriteLogFile();

		ErdsData.status = 0;
		memcpy(pErdsData, &ErdsData, sizeof(ERDSDATA));
		GetDlgItem(IDC_EDIT)->SetWindowText(ErdsData.data);
	}
	DeleteLogFile();

	CDialog::OnTimer(nIDEvent);
}

void CTOKINSDlg::WriteLogFile()
{
	CString strFilePath;

	//로그 폴더 생성
	CTime time =CTime::GetCurrentTime();
	CString folderName = time.Format("%Y%m");
	CFileFind fd;
	if(fd.FindFile(strSendFolderPath) == 0){	//"D:\ERDS_SEND_LOG\" 폴더 생성
		CreateDirectory(strSendFolderPath, NULL);
	}
	strFilePath = strSendFolderPath + folderName;
	if(fd.FindFile(strFilePath) == 0){	//ERDS LOG 하위 월별 폴더 생성
		CreateDirectory(strFilePath, NULL);
	}
	CString fileName = time.Format("%d");
	strFilePath = strFilePath + "\\" + fileName + ".txt";
	//CString strFileTime = time.Format("%Y%m%d%H%M%S");//timestamp
	//CString strFilePath = strFileName + strFileTime + ".log";

	//저장 파일 생성
	CFile file;
	CFileFind finder;
	if(finder.FindFile(strFilePath) == false){	//파일이 없으면 새로 생성
		if(!file.Open(strFilePath, CFile::modeCreate | CFile::modeWrite)){
			CUtil::writeLog("[%s] Fail Open LogFile", __FUNCTION__);
			return;
		}
		file.Close();
	}
	file.Open(strFilePath, CFile::modeWrite);
	file.SeekToEnd();
	//writeLog("file.Open\n");
	//file.Write(len, sizeof(len));
	//strData += "\r\n";
	strcat(ErdsData.data, "\r\n");
	file.Write(ErdsData.data, sizeof(ErdsData.data));
	//m_eValue.SetWindowTextA("");
	//m_eValue.SetWindowTextA(strData);
	file.Close();
}

void CTOKINSDlg::DeleteLogFile()
{
	CString path, file_path, file_name ,strLogDate, day60time, findPath;
	CFileFind fd;
    BOOL bRes, bDelete = false;

	// 로그파일 형태 20111116.log
    // 30일 기준 로그파일 삭제
    CTime CurTime = CTime::GetCurrentTime();
	//writeLog("CTime::GetCurrentTime\n");
    CTime Day60Time;
    Day60Time = CurTime - CTimeSpan(60, 0, 0, 0); // 일, 시, 분, 초  
	day60time = Day60Time.Format("%Y%m");
	findPath = strSendFolderPath + day60time + "\\*.*";
	//writeLog("CurTime - CTimeSpane\n");
	//if(fd.FindFile(findPath) == true){	//4분전 폴더가 있으면
	//	//DeleteFile(findPath);
	//	fd.Close();
	//	SetFileAttributes(findPath,
	//	RemoveDirectory(findPath);
	BOOL bContinue = fd.FindFile(findPath);
	while(bContinue){
		bContinue = fd.FindNextFileA();
		if(fd.IsDots()){
			continue;
		}
		else if(fd.IsDirectory()){
			//DeletePath(fd.GetFilePath());
			::RemoveDirectory((LPCTSTR)fd.GetFilePath());
		}
		else{
			::DeleteFile((LPCTSTR)fd.GetFilePath());
		}
	}
	fd.Close();

	findPath = findPath.Left(findPath.ReverseFind('\\'));
	::RemoveDirectory((LPCTSTR)findPath);
}

void CTOKINSDlg::OnClose()
{
	// TODO: 여기에 메시지 처리기 코드를 추가 및/또는 기본값을 호출합니다.
	closesocket( m_Socket );
	//----------------------------------------------------------
	WSACleanup();

	if(WSACleanup() != 0)
	{
		printf("WSACleanup 실패, 에러 코드 = %u \n",WSAGetLastError());
		return;
	}

	KillTimer(1);

	CDialog::OnClose();
}
