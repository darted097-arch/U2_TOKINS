// TOKINSDlg.cpp : 구현 파일
//

#include "stdafx.h"
#include "TOKINS.h"
#include "TOKINSDlg.h"
#include "Util.h"

#include <wininet.h>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

#define MAXLEN 102400
#define HADERLEN 21

typedef struct{
	int comm_check;
	int status;
	int length;
	char data[25000];
}ERDSDATA;
ERDSDATA ErdsData, *pErdsData;

SOCKET m_Socket;
SOCKET c_s = 0;
SOCKADDR_IN addr;

char sendip[15];
int sendport = 0;
int checkperiod = 0;

//CString strRecvFolderPath;
CString strSendFolderPath;

typedef struct{
	char comm[1];
	char fill1[2];
	char pid[8];
	char fill2[6];
	char fmt[2];
	char fill3[5];
	char descript[30];
	char fill4[26];
}ERDSPID;
ERDSPID ErdsPid;

char PID[3000][9];
char DESCRIPT[3000][30];
char DATATYPE[3000];

int NOof_analog = 0;
int NOof_digital = 0;
char char_Ana [3000][13];
char char_Dig [2000][1];

CString strWriteBuffer;
CString strFileCurTime;
//CString strFileOldTime;
CString strRecvTime;
CString strNowTime;

char SENDDATA[MAXLEN] = "\0";
int SENDDATA_LEN = 0;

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
	DDX_Control(pDX, IDC_LIST, m_List);
}

BEGIN_MESSAGE_MAP(CTOKINSDlg, CDialog)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	//}}AFX_MSG_MAP
	ON_WM_TIMER()
	ON_WM_CLOSE()
	ON_BN_CLICKED(IDC_Btn_Log, &CTOKINSDlg::OnBnClickedBtnLog)
	ON_WM_CONTEXTMENU()	
	ON_COMMAND(ID_CHANGETEXTCOLOR, &CTOKINSDlg::OnChangetextcolor)
	ON_MESSAGE(LM_TRAY_TIP_MESSAGE, OnTrayMessage)
	ON_WM_SIZE()
	ON_COMMAND(ID_MENU_EXIT, OnMenuExit)
	ON_COMMAND(ID_MENU_SHOW, OnMenuShow)
	ON_WM_DESTROY()
	ON_WM_CTLCOLOR()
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

	//중복 실행 방지
	HANDLE hEvent;
	hEvent = CreateEvent(NULL, FALSE, TRUE, AfxGetAppName());
	if(GetLastError() == ERROR_ALREADY_EXISTS){
		AfxMessageBox("이미 실행중입니다.");
		exit(0);
	}


	int screen_x, screen_y;  
	screen_x = (int)GetSystemMetrics(SM_CXSCREEN);
	screen_y = (int)GetSystemMetrics(SM_CYSCREEN);

	SetWindowPos(NULL, (screen_x/2)+1, 1, 0, 0, SWP_NOSIZE);

	// TODO: 여기에 추가 초기화 작업을 추가합니다.
	wchar_t *shm_name = L"Global\\ERDSDATA";
	pErdsData = (ERDSDATA *)simple_shm.Open(shm_name, sizeof(ERDSDATA));

	ErdsData.status = 0;
	memset(ErdsData.data, 0x00, sizeof(ErdsData.data));
	ErdsData.length = 0;

	CTime time =CTime::GetCurrentTime();		
	CString strTime = time.Format("%Y/%m/%d %H:%M:%S");//timestamp
	GetDlgItem(IDC_StartTime)->SetWindowText(strTime);

	GetSetting();

	GetErdsPID();

	checkInternet = 0;
	//EnableInternet();

	CString strIP, strPort, strSetting;
	strIP.Format("%s", sendip);
	strPort.Format("%d", sendport);
	strSetting = strIP + ", " + strPort;
	GetDlgItem(IDC_EDIT_SETTING)->SetWindowText(strSetting);

	GetDlgItem(IDC_Status)->SetWindowText("Try Connect...");
	GetDlgItem(IDC_Status)->SetWindowText("Try Connect...");

#ifdef TCP
	StartTCP();
#endif

#ifdef UDP
	StartUDP();
#endif

	SetTimer(1, checkperiod, NULL);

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

void CTOKINSDlg::GetSetting()
{
	//CUtil::writeLog("[%s]", __FUNCTION__);
	char t_line[150];
	char str[50];
	char *pdest;
	int result;

	ifstream infile;
	infile.open(".\\ERDS_SETTING.ini", ifstream::in);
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
				//else if((strcmp(str, "SEND_IP_ADDRESS") >= 0))
				if((strstr(str, "SEND_IP_ADDRESS") != NULL))
				{
					pdest = strchr(t_line, '=');
					result = pdest - t_line + 1;
					sscanf(t_line + result, "%s", sendip);
				}
				//else if((strcmp(str, "SEND_PORT_NUMBER") >= 0))
				else if((strstr(str, "SEND_PORT_NUMBER") != NULL))
				{
					pdest = strchr(t_line, '=');
					result = pdest - t_line + 1;
					sscanf(t_line + result, "%d", &sendport);
				}
				/*
				else if (strstr(str, "RECV_FOLDER_PATH") != NULL)
				{
					pdest = strchr(t_line, '=');
					result = pdest - t_line + 1;
					//while (t_line[result] == ' ')	
					//{
					//	result++;
						strRecvFolderPath = t_line + result;
						strRecvFolderPath.Replace(_T("\""), _T(""));
					//}
					//sscanf(t_line + result, "%s", folderPath);
				}
				*/
				//else if (strcmp(str, "SEND_FORDER_PATH") >= 0)
				else if (strstr(str, "SEND_FOLDER_PATH") != NULL)
				{
					pdest = strchr(t_line, '=');
					result = pdest - t_line + 1;
					//while (t_line[result] == ' ')	
					//{
					//	result++;
						strSendFolderPath = t_line + result;
						strSendFolderPath.Replace(_T("\""), _T(""));
					//}
					//sscanf(t_line + result, "%s", folderPath);
				}
				else if((strstr(str, "CHECK_PERIOD") != NULL))
				{
					pdest = strchr(t_line, '=');
					result = pdest - t_line + 1;
					sscanf(t_line + result, "%d", &checkperiod);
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
		return;
	}
	//SOCKADDR_IN addr;
	addr.sin_family   = AF_INET;
	addr.sin_port   = htons(sendport);
	//addr.sin_addr.s_addr = INADDR_ANY;
	addr.sin_addr.s_addr = inet_addr(sendip);
}
/*
BOOL CTOKINSDlg::EnableInternet()
{
	DWORD flag;
	static int status = 0;
	if(InternetGetConnectedState(&flag, 0)) // 정상적으로 검사됨
	{
		if(status == 0){
			if((flag & INTERNET_CONNECTION_MODEM) != 0)
				CUtil::writeLog("Modem으로 인터넷 사용중");
			if((flag & INTERNET_CONNECTION_LAN) != 0)
				CUtil::writeLog("LAN으로 인터넷 사용중");
			if((flag & INTERNET_CONNECTION_PROXY) != 0)
				CUtil::writeLog("Proxy로 인터넷 사용중");
			if((flag & INTERNET_CONNECTION_MODEM_BUSY) != 0)
				CUtil::writeLog("Modem을 다른 용도로 사용중");
			if((flag & INTERNET_RAS_INSTALLED) != 0)
				CUtil::writeLog("RAS가 설치되어 있음");
			if((flag & INTERNET_CONNECTION_OFFLINE) != 0)
				CUtil::writeLog("오프라인");
			if((flag & INTERNET_CONNECTION_CONFIGURED) != 0)
				CUtil::writeLog("인터넷 연결이 설정되었음");
			status = 1;
			checkInternet = 1;
		}
		return TRUE;
	}
	else{
		if(status == 1){
			CUtil::writeLog("LAN 상태 확인 요망");
			status = 0;
			checkInternet = 0;
		}
		return FALSE;
	}
}*/

void CTOKINSDlg::StartUDP()
{
	//****************************************************
	// UDP 소켓 생성
	//****************************************************
	WSADATA wsadata;
	if( WSAStartup( MAKEWORD( 2, 2 ), &wsadata ) != 0 ) {
		CUtil::writeLog("[%s] Fail Initialize socket", __FUNCTION__);
		return; 
	}
	//----------------------------------------------------------

	m_Socket = socket( AF_INET, SOCK_DGRAM, IPPROTO_UDP );

	if( m_Socket == SOCKET_ERROR ) {
		CUtil::writeLog("[%s] Fail Create Socket", __FUNCTION__);
		return;
	}
	//SOCKADDR_IN addr;
	addr.sin_family   = AF_INET;
	addr.sin_port   = htons(sendport);
	//addr.sin_addr.s_addr = INADDR_ANY;
	addr.sin_addr.s_addr = inet_addr(sendip);
}

void CTOKINSDlg::OnTimer(UINT_PTR nIDEvent)
{
#ifdef TCP
	connect ( m_Socket, (struct sockaddr *)&addr, sizeof(addr));
#endif

	//EnableInternet();

	checkInternet=1;
	if(checkInternet == 1){
		GetDlgItem(IDC_Status)->SetWindowText("Connected!");

		// TODO: 여기에 메시지 처리기 코드를 추가 및/또는 기본값을 호출합니다.
		//char *chData = "";
		memcpy((char *)&ErdsData, pErdsData, sizeof(ERDSDATA));
		char tt[18];
		//strncpy(&tt[0], &ErdsData.data[4], 8);
		strncpy(&tt[0], &ErdsData.data[5], 8);
		tt[8] = 0x20;
		//strncpy(&tt[9], &ErdsData.data[12], 8);
		strncpy(&tt[9], &ErdsData.data[13], 8);
		tt[17] = 0x00;
		strFileCurTime.Format("%s", tt);

		//CUtil::writeLog("erds status %d", ErdsData.status);
		if(ErdsData.status == 0){	//보낼 데이터 있을 경우
			CTime date = CTime::GetCurrentTime();
			strNowTime.Format("%02d/%02d/%02d %02d:%02d:%02d", date.GetMonth(), date.GetDay(), date.GetYear()%100, date.GetHour(), date.GetMinute(), date.GetSecond());

			//CUtil::writeLog("comm check %d", ErdsData.comm_check);
			if(ErdsData.comm_check >= 3){
				GetDlgItem(IDC_Status2)->SetWindowText("Disconnected PMS!");
				if(ErdsData.comm_check % 3 == 0) CUtil::writeLog("Disconnected PMS!");
			}
			else{
				GetDlgItem(IDC_Status2)->SetWindowText("Connected!");
				strRecvTime = strNowTime;

				GetDlgItem(IDC_RecvTime)->SetWindowText(strRecvTime);

#ifdef TCP
				send(m_Socket, ErdsData.data, ErdsData.length, 0);
#endif

#ifdef UDP
				//***********보내는 데이터 양식 수정 : 140117******************
				char temp_buf[MAXLEN] = "\0";
				memcpy(&temp_buf[0], ErdsData.data, sizeof(ErdsData.data));

		//		char SENDDATA[9300] = "\0";
				memset(SENDDATA, '\0', sizeof(SENDDATA));
 				strcpy(SENDDATA, "DATE: ");
				strcat(SENDDATA, strFileCurTime);
				strcat(SENDDATA, "\r\n");
				int totalPID = NOof_analog + NOof_digital;
				int j = 0;
				for(int i = 0; i < totalPID; i++){
					char chi[5] = "\0";
					itoa(i, chi, 10);
					strcat(SENDDATA, chi);
					strcat(SENDDATA, "|");
					strncat(SENDDATA, PID[i], 8);
					strcat(SENDDATA, "|");  
					if(DATATYPE[i] == 'D'){
						//if(temp_buf[12*NOof_analog + 20 + j] == 'T'){
						if(temp_buf[12*NOof_analog + HADERLEN + j] == 'T'){
							strcat(SENDDATA, "1");
							strcat(SENDDATA, "|D|\r\n");
							j++;
						}
						else{
							strcat(SENDDATA, "0");
							strcat(SENDDATA, "|D|\r\n");
							j++;
						}
					}
					else if(DATATYPE[i] == 'A'){
						//strncat(SENDDATA, &temp_buf[12 * i + 20], 12);
						strncat(SENDDATA, &temp_buf[12 * i + HADERLEN], 12);
						strcat(SENDDATA, "|A|\r\n");
					}
				}
		//		int LEN = 0;
				SENDDATA_LEN = 0;
				for(int j = 0; j < MAXLEN; j++){
					if(SENDDATA[j] != '\0'){
						SENDDATA_LEN++;
					}
				}

				unsigned char CRC = 0x00;
				for(int i = 0; i < SENDDATA_LEN; i++){
					CRC ^= SENDDATA[i];
				}
				SENDDATA[SENDDATA_LEN + 1] = CRC;
				SENDDATA_LEN = SENDDATA_LEN + 1;

				date = CTime::GetCurrentTime();
				strNowTime.Format("%02d/%02d/%02d %02d:%02d:%02d", date.GetMonth(), date.GetDay(), date.GetYear()%100, date.GetHour(), date.GetMinute(), date.GetSecond());
				GetDlgItem(IDC_SendTime)->SetWindowText(strNowTime);

				//sendto(m_Socket, ErdsData.data, ErdsData.length + 2, 0, (struct sockaddr *)&addr, sizeof(addr));
				sendto(m_Socket, SENDDATA, SENDDATA_LEN, 0, (struct sockaddr *)&addr, sizeof(addr));
#endif
			}

			//strFileOldTime = strFileCurTime;
			//strFileOldTime = strNowTime;

			ErdsData.status = 1;
			memcpy((char *)pErdsData, (char *)&ErdsData, sizeof(ERDSDATA));

			AddLbItem();

			WriteLogFile();
		}
		//else{	//보낼 데이터 없는 경우
			//GetDlgItem(IDC_SendTime)->SetWindowText(strFileOldTime);
		//}

		// 로그 출력, ip, port
		CString strIP, strPort, strSetting;
		strIP.Format("%s", sendip);
		strPort.Format("%d", sendport);
		strSetting = strIP + ", " + strPort;
		GetDlgItem(IDC_EDIT_SETTING)->SetWindowText(strSetting);
		//GetDlgItem(IDC_EDIT_SETTING)->SetWindowText(ErdsData.data);

		DeleteLogFile();
	}
	else{
		static unsigned char chkcount = 1;
		GetDlgItem(IDC_Status)->SetWindowText("Check Internet!");

		if(chkcount % 10 == 0){
			CUtil::writeLog("Send Error! Check Internet!");
		}
		chkcount++;
	}

	CDialog::OnTimer(nIDEvent);
}

void CTOKINSDlg::WriteLogFile()
{
	CString strFilePath;

	//로그 폴더 생성
	CTime time =CTime::GetCurrentTime();
	CString folderName = time.Format("%Y%m");
	CFileFind fd;
	if(fd.FindFile(strSendFolderPath) == 0){	//폴더 생성
		CreateDirectory(strSendFolderPath, NULL);
	}
	strFilePath = strSendFolderPath + "\\" + folderName;
	if(fd.FindFile(strFilePath) == 0){	//하위 월별 폴더 생성
		CreateDirectory(strFilePath, NULL);
	}
	CString fileName = time.Format("%d");
	strFilePath = strFilePath + "\\" + fileName + ".txt";
	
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

	/**********140122 파일 저장 양식 수정*******
	char chTime[16];
	strncpy(chTime, &ErdsData.data[4], 16);
	file.Write(chTime, sizeof(chTime));
	file.Write("\r\n", 2);
	file.Write(strWriteBuffer, strWriteBuffer.GetLength());
	********************************************/

	file.Write(SENDDATA, SENDDATA_LEN);
	//strcat(ErdsData.data, "\r\n");
	//file.Write(ErdsData.data, sizeof(ErdsData.data));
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
	findPath = strSendFolderPath + "\\" + day60time + "\\*.*";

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
	ShowWindow(SW_HIDE);
	TrayStateSetup(NIM_ADD, "TOKINS");
}

void CTOKINSDlg::GetErdsPID()
{
	memset(PID, ' ', sizeof(PID));
	memset(DESCRIPT, ' ', sizeof(DESCRIPT));

	char t_line[80];

	ifstream infile;
	infile.open(".\\ERDS.ini", ifstream::in);
	if (! infile.is_open())
	{
		// Error on opening file
		CUtil::writeLog("[%s] Fail ini \n", __FUNCTION__);
		return;
	}
	else
	{
		// do while end of file or end of test
		static int i = 0;
		while(! infile.eof() )
		{
			memset(t_line, ' ', sizeof(t_line));
			memset((ERDSPID *)&ErdsPid, '\t', sizeof(ERDSPID));
			// read line 
			//infile.getline(t_line, 80);
			infile.getline(t_line, sizeof(t_line));
			memcpy((ERDSPID *)&ErdsPid, t_line, sizeof(ERDSPID));
            ErdsPid.fmt[1] = 0x00;
			if(strcmp(&ErdsPid.comm[0], "*") < 0){
				strncpy(PID[i], ErdsPid.pid, 8);
				//PID[i][8] = 0x00;
				PID[i][8] = '\n';
				char * p = strchr(ErdsPid.descript, 0x00);
				int result = p - ErdsPid.descript - 1;
				strncpy(DESCRIPT[i], ErdsPid.descript, result);
				DESCRIPT[i][result] = 0x20;
				DESCRIPT[i][30] = 0x00;
					
				if(ErdsPid.fmt[0] == 'E'){
					DATATYPE[i] = 'A';
					NOof_analog ++;					}
				else if(ErdsPid.fmt[0] == 'F'){
					DATATYPE[i] = 'A';
					NOof_analog ++;					}
				else if(ErdsPid.fmt[0] == 'L'){
					DATATYPE[i] = 'D';
					NOof_digital ++;
				}
				i++;
			}
		}
	}
}

void CTOKINSDlg::AddLbItem()
{
	m_List.ResetContent();
	strWriteBuffer = "";

	char tmp_data[25000]= "";
	int i, k, m = 0;

	strcpy (tmp_data, ErdsData.data);
	for(i = 0; i < NOof_analog ; i++)
	{
		//k = (i * 12) + 20;
		k = (i * 12) + HADERLEN;
		strncpy(char_Ana[i], &tmp_data[k], 12);
		char_Ana[i][12] = 0x00;
	}
	//k = (NOof_analog * 12) + 20;
	k = (NOof_analog * 12) + HADERLEN;
	for(i = 0; i < NOof_digital; i++)
	{
		strncpy(char_Dig[i], &tmp_data[k], 1);
		//char_Dig[i][2] = 0x00;
		k++;
	}
     
	char buf[80];
	k = 0;
	for(i = 0; i < (NOof_analog + NOof_digital); i++){
		memset(buf, 0x20, sizeof(buf));
		strncpy(&buf[0], PID[i], 8);
		strncpy(&buf[8], "  ", 2);
		strncpy(&buf[10], "\t", 1);
		strncpy(&buf[11], DESCRIPT[i], 30);
		strncpy(&buf[41], "  ", 2);
		strncpy(&buf[43], "\t", 1);
		if(!(ErdsData.comm_check >= 3)){
			if (i > (NOof_analog -1)) {
				strncpy(&buf[44], char_Dig[k], 1);
				k++;
			}
			else
			{
				strncpy(&buf[44], char_Ana[i], 12);
			}
		}
		buf[60] = 0x00;
		//buf[79] = 0x0a;

		//CString Buffer;
		//Buffer.Format("%s", buf);
		//memset(buf, 0x31, sizeof(buf));
		m_List.AddString(buf);
		strWriteBuffer += buf;
		strWriteBuffer += "\r\n";
		//GetDlgItem(IDC_Value)->se
		//GetDlgItem(IDC_Value)->SetWindowText(Buffer);
	}
}

void CTOKINSDlg::OnBnClickedBtnLog()
{
	// TODO: 여기에 컨트롤 알림 처리기 코드를 추가합니다.
	CTime time = CTime::GetCurrentTime();
	CString strTime = time.Format("%Y%m%d");
	strTime = "C:\\ERDS_LOG\\TOKINS EVENT LOG\\" + strTime + ".txt";
	ShellExecute(NULL, "open","notepad",strTime, NULL, SW_SHOW);
}

void CTOKINSDlg::OnContextMenu(CWnd* /*pWnd*/, CPoint point)
{
	// TODO: 여기에 메시지 처리기 코드를 추가합니다.
	TV_HITTESTINFO hit_info, hit_info2;
	::GetCursorPos(&hit_info.pt);
	memcpy(&hit_info2, &hit_info, sizeof(hit_info));
	::ScreenToClient(m_List.m_hWnd, &hit_info.pt);

	int nCount = m_List.GetCount();
	CRect rect;
	m_List.GetItemRect(nCount-1, rect);

	if(hit_info.pt.y > rect.bottom)
		return;

	BOOL bRet = FALSE;
	int nIndex = m_List.ItemFromPoint(hit_info.pt, bRet);

	if(bRet == FALSE)
	{
		m_List.SetCurSel(nIndex);

		CMenu menu, *pMenu;
		menu.LoadMenu(IDR_MENU_POPUP);
		pMenu = menu.GetSubMenu(0);
		pMenu->TrackPopupMenu(TPM_LEFTALIGN, point.x, point.y, this);
	}
}

void CTOKINSDlg::OnChangetextcolor()
{
	// TODO: 여기에 명령 처리기 코드를 추가합니다.
	COLORREF m_Color;
	CColorDialog dlg;

	if(dlg.DoModal() == IDOK){
		m_Color = dlg.GetColor();
	}		
}

// 트레이에 등록 또는 해제하는 함수이다.
// parm_command : 트레이에 등록, 해제, 변경 옵션을 지정
// parm_tip_string : 등록된 트레이 아이콘에 마우스를 가져갔을 때 툴팁에 출력될 메시지
void CTOKINSDlg::TrayStateSetup(int parm_command, const char *parm_tip_string)
{
    NOTIFYICONDATA taskbar_notify_data;
//    strcpy(taskbar_notify_data.szTip, CharToWChar(parm_tip_string));
	memset( taskbar_notify_data.szTip, 0, sizeof(taskbar_notify_data.szTip) );  
//	MultiByteToWideChar( CP_ACP, MB_COMPOSITE, parm_tip_string, -1, taskbar_notify_data.szTip, 9 );;

 
    switch(parm_command){
        // 트레이에 등록
        case NIM_ADD :
            taskbar_notify_data.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
            break;
        // 트레이에서 해제
        case NIM_DELETE :
            taskbar_notify_data.uFlags = 0;
            break;
        // 이미 등록된 정보를 변경
        case NIM_MODIFY :
            taskbar_notify_data.uFlags = NIF_TIP | NIF_ICON;
            break;
    }
 
    taskbar_notify_data.uID = (UINT)IDR_MAINFRAME;
    taskbar_notify_data.cbSize = sizeof(NOTIFYICONDATA);
    taskbar_notify_data.hWnd = this->m_hWnd;
 
    // 트레이 아이콘에서 발생되는 상태에 대한 정보를 건네 받을 메시지 지정
    taskbar_notify_data.uCallbackMessage = LM_TRAY_TIP_MESSAGE;
 
    // IDI_ICON1 : 리소스탭의 Icon 항목에 트레이에 등록됐을 때 나타낼 아이콘의 아이디
    taskbar_notify_data.hIcon = AfxGetApp()->LoadIcon(IDI_ICON1);
 
    // 트레이에 등록할 정보(NOTIFYICONDATA)를 시스템에 전달하여 트레이에 등록한다.
    Shell_NotifyIcon(parm_command, &taskbar_notify_data);
}

// 트레이에 존재하는 아이콘의 정보가 변경될 때 전달되는 메시지를 위한 핸들러
// 본 메시지는 프로그래머가 트레이에 등록하기 전에 NOTIFYICONDATA 구조체에
// 저장했던 uCallbackMessage 항목의 메시지를 통해 전달된다.
LRESULT CTOKINSDlg::OnTrayMessage(WPARAM wParam, LPARAM lParam)
{
    if(UINT(wParam) == IDR_MAINFRAME){
        // 트레이 아이콘 위에서 마우스 왼쪽버튼이 클릭되었다면 프로그램을
        // 최상위로 올려주는 기능을 구현
        if(lParam == WM_LBUTTONDOWN){
			ShowWindow(SW_RESTORE);
            //ShowWindow(SW_SHOWNORMAL);
            //BringWindowToTop();
            SetForegroundWindow();
			TrayStateSetup(NIM_DELETE, "TOKINS");
        }
		if(lParam == WM_RBUTTONDOWN){
//		case WM_RBUTTONDOWN:     // 트레이아이콘 오른쪽버튼 클릭시 팝업메뉴창 띄운다.
			CPoint ptMouse;
			::GetCursorPos(&ptMouse);

			char   szStr[MAX_PATH*3];
			CMenu menu;
			menu.LoadMenu(IDR_MENU1);			
			CMenu *pMenu = menu.GetSubMenu(0);
			pMenu->TrackPopupMenu(TPM_LEFTALIGN | TPM_RIGHTBUTTON, ptMouse.x, ptMouse.y, AfxGetMainWnd());
		}
	}
    return 0;
}

void CTOKINSDlg::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);
	if (nType==SIZE_MINIMIZED)
	{
		ShowWindow(SW_SHOWMINIMIZED);
		PostMessage(WM_SHOWWINDOW, FALSE, SW_OTHERUNZOOM);
		TrayStateSetup(NIM_ADD, "TOKINS");
	}

	// TODO: 여기에 메시지 처리기 코드를 추가합니다.
}

void CTOKINSDlg::OnMenuExit() 
{
	OnDestroy();
	OnClose();
}

void CTOKINSDlg::OnMenuShow() 
{
	ShowWindow(SW_RESTORE);      
    SetForegroundWindow();
	TrayStateSetup(NIM_DELETE, "TOKINS");
}

void CTOKINSDlg::OnDestroy()
{
	CDialog::OnDestroy();

	// TODO: 여기에 메시지 처리기 코드를 추가합니다.
	TrayStateSetup(NIM_DELETE, "TOKINS");

	closesocket( m_Socket );
	//----------------------------------------------------------
	WSACleanup();

	if(WSACleanup() != 0)
	{
		printf("WSACleanup 실패, 에러 코드 = %u \n",WSAGetLastError());
		return;
	}

	KillTimer(1);

	OnOK();
}

HBRUSH CTOKINSDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
	HBRUSH hbr = CDialog::OnCtlColor(pDC, pWnd, nCtlColor);

	// TODO:  여기서 DC의 특성을 변경합니다.

	switch(nCtlColor){
		case CTLCOLOR_STATIC:
		{
			if(pWnd->GetDlgCtrlID() == IDC_Status && CTOKINSDlg::checkInternet == 0){
				pDC->SetTextColor(RGB(255,0,0));
			}
			else{
				pDC->SetTextColor(RGB(0,0,0));
			}

			if(pWnd->GetDlgCtrlID() == IDC_Status2 && ErdsData.comm_check >= 3){
				pDC->SetTextColor(RGB(255,0,0));
			}
			else{
				pDC->SetTextColor(RGB(0,0,0));
			}
		}
	}
	// TODO:  기본값이 적당하지 않으면 다른 브러시를 반환합니다.
	return hbr;
}
