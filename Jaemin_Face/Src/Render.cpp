#pragma warning(disable:4267 4996)
#include "Windows.h"
#include "stdio.h"
#include "tchar.h"
#include "math.h"
#include "Render.h"

TCHAR* g_WindowName = _T("JAEMIN :: SW-Renderer : Line 03 (+Face)");

/////////////////////////////////////////////////////////////////////////////
//
//  전역 데이터들.
//
extern HWND g_hWnd;

// 삼각형 구성 정보
enum {
    PT_NONE_ = 0x00,
    PT_V0_ = 0x01,
    PT_V1_ = 0x02,
    PT_V2_ = 0x04,

    PT_MAX_ = 3,
    PT_1_ = PT_V0_,
    PT_2_ = (PT_V0_ | PT_V1_),
    PT_3_ = (PT_V0_ | PT_V1_ | PT_V2_),

    PT_COMPLETED_ = (PT_V0_ | PT_V1_ | PT_V2_)
};

// 입력된 삼각형 정점
POINT g_Vtx[PT_MAX_];
POINT g_VtxClear = { 0, 0 };
POINT g_VtxTemp = { 0, 0 };

DWORD g_PtCheck = PT_NONE_;

// 렌더타겟(RenderTarget : Back-Buffer) 구성용 핸들
HBITMAP  g_hBmpRT = NULL;
HDC      g_hSurfaceRT = NULL;
COLORREF g_BkColor = RGB(0, 0, 255);
#define  g_hRT   g_hSurfaceRT           // g_hSurfaceRT를 짧게 부르기 위한 별명

// 라인 그리기 펜
HPEN g_hPenDash;
HPEN g_hPenWhite;
HPEN g_hPenGreen;

// 정점정보 보기
BOOL g_bShowVtxInfo = TRUE;

////////////////////////////////////////////////////////////////////////////////
//
//! 게임 데이터 및 렌더링 자원을 불러옵니다.
//
int DataLoading()
{
    // 라인용 데이터 펜 일부만 생성

    /*
    g_hPenDash = CreatePen(PS_DASH, 1, RGB(255, 255, 255));   
	g_hPenWhite = CreatePen(PS_SOLID, 1, RGB(255, 255, 255));    
    */

    g_hPenGreen = CreatePen(PS_SOLID, 1, RGB(0, 255, 0));

    return true;
}

/////////////////////////////////////////////////////////////////////////////
//
//! 게임 데이터 및 렌더링 자원을 해제합니다.
//
void DataRelease()
{
    // 데이터 해제 코드를 여기에 적기
    // 라인용 데이터 펜을 생성했다면 제거하기

    /*
    DeleteObject(g_hPenDash);		 
	DeleteObject(g_hPenWhite);		 
    */

    DeleteObject(g_hPenGreen);

}

//////////////////////////////////////////////////////////////////////////////
//
// 모든 그리기 정보 초기화
//
void LineClear()
{
    // 정점 3개를 초기화
    for (int i = 0; i < PT_MAX_; i++)
    {
        g_Vtx[i] = g_VtxClear;
    }

}

//////////////////////////////////////////////////////////////////////////////
void LineUpdate(POINT pt)
{
    // main.cpp에서 win proc에서 호출함
    //마우스 좌클릭을 하면 LineUpdate가 호출되고 해당 위치의 x,y 좌표가 있는 pt가 매개변수로 전해짐
    switch (g_PtCheck)
    {
        
    case PT_NONE_:
        
    case PT_COMPLETED_:
        g_Vtx[0] = pt;
        g_Vtx[1] = g_VtxClear;
        g_Vtx[2] = g_VtxClear;
        g_PtCheck = PT_1_;		        // 첫 번째 점 입력		
        break;

        
    case PT_1_:
        g_Vtx[1] = pt;
        g_PtCheck = PT_2_;				// 두 번쨰 점 입력
        break;

        //3번째 입력시..
    case PT_2_:
        g_Vtx[2] = pt;
        g_PtCheck = PT_COMPLETED_;		// 세 번째 점 입력
        break;
    }

}

//////////////////////////////////////////////////////////////////////////////

// 전체 상태를 보고 무엇을 그릴지 결정
void LineDraw()
{
    // LineUpdate에서 업데이트 된 내용을 바탕으로 실제로 선을 그리기
    switch (g_PtCheck)
    {
    case PT_1_:
        CrossDraw(g_Vtx[0], _T("v0"));
        break;

    case PT_2_:
        CrossDraw(g_Vtx[0], _T("v0"));
        CrossDraw(g_Vtx[1], _T("v1"));

 
        LineDraw(g_Vtx[0], g_Vtx[1]);
        break;

    case PT_COMPLETED_:
        if (g_bShowVtxInfo)						//정점 정보 출력..
        {
            for (int i = 0; i < PT_MAX_; i++)
                CrossDraw(g_Vtx[i], _T("v%d"), i);
        }
        FaceDraw();
        break;
    }
}

////////////////////////////////////////////////////////////////////////////////
//
//! 직선 그리기 : sp -> ep
//실제로 직선 하나만 그림
void LineDraw(POINT sp, POINT ep)
{
    // 윈도우 GDI를 사용해서 직선 그리기
    // sp에서 ep까지 선 긋기
    //MoveToEx(g_hRT, sp.x, sp.y, NULL);
    //LineTo(g_hRT, ep.x, ep.y);

    // 사용자 정의 함수 버전으로 그려보고 GDI랑 비교해보기 <- 과제 내용
    // 점 2개가 주어졌을 때, 기울기를 구하고 y = ax+ b의 그래프를 그리면 됨
    // 좌표는 sp.x부터 ep.x까지

    // 1. 수직선 처리 (기울기가 무한대인 경우)
    if (sp.x == ep.x)
    {
        int yStart = min(sp.y, ep.y);
        int yEnd = max(sp.y, ep.y);
        for (int y = yStart; y <= yEnd; y++)
            SetPixel(g_hRT, sp.x, y, RGB(255, 255, 255));
        return;
    }

    // 기울기(a) 계산
    float a = (float)(ep.y - sp.y) / (float)(ep.x - sp.x);
    float b = sp.y - a * sp.x;


    // 기울기에 따라 기준축을 다르게 잡지 않았더니 선이 끊김
    if (fabs(a) <= 1.0f) // 완만한 선 (가로로 긴 선)
    {
        int xStart = min(sp.x, ep.x);
        int xEnd = max(sp.x, ep.x);
        for (int x = xStart; x <= xEnd; x++)
        {
            int y = (int)(a * x + b); 
            SetPixel(g_hRT, x, y, RGB(255, 255, 255));
        }
    }
    else // 가파른 선 (세로로 긴 선)
    {
        int yStart = min(sp.y, ep.y);
        int yEnd = max(sp.y, ep.y);
        for (int y = yStart; y <= yEnd; y++)
        {
            // x = (y - b) / a 공식을 사용
            // 기울기가 크면, x값이 늘어남에 따라 y값이 더 크게 변함 
            // 점과 점 사이에 공백이 발생함
            // 따라서 기준을 y로 해서 x를 채워 나가는 방식으로 바꾸기
            int x = (int)((y - b) / a);
            SetPixel(g_hRT, x, y, RGB(255, 255, 255));
        }
    }

}

//////////////////////////////////////////////////////////////////////////////
//
//! 쇄선(임시라인) 그리기 : sp -> ep
//
void LineDashDraw(POINT sp, POINT ep)
{
    /*
    HPEN hOldPen = (HPEN)SelectObject(g_hRT, g_hPenDash);
    MoveToEx(g_hRT, sp.x, sp.y, NULL);
    LineTo(g_hRT, ep.x, ep.y);
    SelectObject(g_hRT, hOldPen);
    */
}

//////////////////////////////////////////////////////////////////////////////
//
//! 삼각형 그리기.
//
void FaceDraw()
{
    //라인 그리기.. : v0->v1
    LineDraw(g_Vtx[0], g_Vtx[1]);

    //라인 그리기.. : v0->v2
    LineDraw(g_Vtx[0], g_Vtx[2]);

    //라인 그리기.. : v1->v2
    LineDraw(g_Vtx[1], g_Vtx[2]);

}

////////////////////////////////////////////////////////////////////////////////
//
//! 십자선 그리기 : 마우스 클릭 위치
//
void CrossDraw(POINT pt, TCHAR* name, ...)
{
    HPEN hOldPen = (HPEN)SelectObject(g_hRT, g_hPenGreen);

    MoveToEx(g_hRT, pt.x - 5, pt.y, NULL);
    LineTo(g_hRT, pt.x + 5, pt.y);

    MoveToEx(g_hRT, pt.x, pt.y - 5, NULL);
    LineTo(g_hRT, pt.x, pt.y + 5);

    va_list  vl;
    TCHAR buff[80] = _T("");
    va_start(vl, name);
    _vstprintf(buff, name, vl);

    TextOut(g_hRT, pt.x, pt.y, buff, _tcslen(buff));

    SelectObject(g_hRT, hOldPen);

}

//////////////////////////////////////////////////////////////////////////////

//GDI 렌더링 상태를 설정하는 함수
void BeginScene()
{

    // SetBkMode는 글자나 점선 등을 그릴 때 배경을 어떻게 처리할지 정하는 GDI 함수
    SetBkMode(g_hRT, TRANSPARENT);

    //이제부터 g_hRT에 그릴 준비를 한다
    //텍스트나 점선 등을 그릴 때 배경은 투명하게 처리한다
    //화면 DC가 아니라 렌더 타겟 DC에 그린다

}

//////////////////////////////////////////////////////////////////////////////
//
//! 장면 그리기 종료.
//
void EndScene()
{
    // BeginScene()에서 GetDC()를 하지 않기 때문에 EndScene()에서 ReleaseDC()도 하지 않는 것
    // 따라서 아무것도 하지 않는다
}

//////////////////////////////////////////////////////////////////////////////
//
//! 작업영역 "렌더타겟" 클리어.

void Clear(COLORREF col)
{
    // SceneRender 함수에서 BeginScene() 이후에 호출
    //렌더타겟 DC인 g_hRT 전체를 특정 색으로 지우는 함수
    HBRUSH hBrush = CreateSolidBrush(col);
    RECT rc;
    GetClientRect(g_hWnd, &rc);
    FillRect(g_hRT, &rc, hBrush);
    DeleteObject(hBrush);

}

//////////////////////////////////////////////////////////////////////////////
//
//장면 출력
//
// Render Target의 내용을 Front Buffer로 출력
void Present()
{
    // Back Buffer을 Front Buffer로 복사
    RECT rc;
    GetClientRect(g_hWnd, &rc);
    HDC hdc = GetDC(g_hWnd);
    BitBlt(hdc, 0, 0, rc.right, rc.bottom, g_hRT, 0, 0, SRCCOPY);
    ReleaseDC(g_hWnd, hdc);

}

///////////////////////////////////////////////////////////////////////////////
//
//! 백버퍼용 렌더타겟 생성.
//
int RenderTargetCreate(HWND hwnd)
{
    RECT rc; 
    GetClientRect(hwnd, &rc);                                               // 클라이언트 영역 크기 획득

    HDC hdc = GetDC(hwnd);                                                  // 윈도우 화면 DC 획득

    g_hRT = CreateCompatibleDC(hdc);										// 화면 DC와 호환되는 메모리 DC 생성
    g_hBmpRT = (HBITMAP)CreateCompatibleBitmap(hdc, rc.right, rc.bottom);	// 클라이언트 영역 크기만큼 백버퍼용 비트맵 생성

    SelectObject(g_hRT, g_hBmpRT);                                          // 메모리 DC에 비트맵을 연결
    ReleaseDC(hwnd, hdc);                                                   // 사용한 화면 DC 반환

    return TRUE;
}

///////////////////////////////////////////////////////////////////////////////
//
//! 렌더타겟 제거.
//
void RenderTargetRelease()
{
    DeleteObject(g_hBmpRT);
    DeleteDC(g_hRT);

}

/////////////////////////////////////////////////////////////////////////////
//
//! 타이머의 초당 프레임률(fps)를 출력합니다.
//
void PutFPS(int x, int y)
{
    static UINT  frm = 0;
    static float fps = 0.0f;
    ++frm;
    static ULONGLONG oldtime = GetTickCount64();
    ULONGLONG		 nowtime = GetTickCount64();

    UINT time = (UINT)(nowtime - oldtime);
    if (time >= 1000)
    {
        fps = (float)(frm * 1000) / (float)time;
        frm = 0;
        oldtime = nowtime;
    }

    DrawText(x, y, RGB(255, 255, 255), _T("FPS=%.1f/%d      "), fps, time);

}

/////////////////////////////////////////////////////////////////////////////
//
//! 문자열을 출력합니다. (GDI)
//
void DrawText(int x, int y, COLORREF col, TCHAR* msg, ...)
{
    TCHAR buff[128] = _T("");
    va_list vl;
    va_start(vl, msg);
    _vstprintf(buff, msg, vl);
    va_end(vl);

    RECT rc = { x, y, x + 800, y + 600 };

    
    SetTextColor(g_hRT, col);
  
    DrawText(g_hRT, buff, (int)_tcslen(buff), &rc, DT_WORDBREAK);
    SetTextColor(g_hRT, RGB(255, 255, 255));
  

}

///////////////////////////////////////////////////////////////////////////////
//
//! 도움말을 출력합니다.
//
void ShowInfo()
{
    static bool bShow = true;
    if (IsKeyUp(VK_F1)) bShow ^= true;

    PutFPS(1, 1);

    if (!bShow) return;

    // Today's Topic.	 
    int x = 300, y = 1;
    COLORREF col = RGB(255, 255, 255);
    
    DrawText(x, y, col, _T("%s"), g_WindowName);


    x = 1, y = 1;
    DrawText(x, y += 16, col, _T("도움말: F1"));
    DrawText(x, y += 16, col, _T("정점정보: F2 (%s)"), g_bShowVtxInfo ? _T("ON") : _T("OFF"));

    y += 16;
    DrawText(x, y += 16, col, _T("[Line]"));
    DrawText(x, y += 16, col, _T("정점 입력 : L-Button"));
    DrawText(x, y += 16, col, _T("정점 리셋 : R-Button"));

    for (int i = 0; i < PT_MAX_; i++)
    {
        DrawText(x, y += 16, col, _T("v%d = {%d, %d}"), i, g_Vtx[i].x, g_Vtx[i].y);
    }

}

////////////////////////////////////////////////////////////////////////////////
//
//! 게임 장면을 렌더링합니다.
//
void SceneRender()
{
    if (IsKeyUp(VK_F2)) g_bShowVtxInfo ^= TRUE;


    BeginScene();
    Clear(RGB(0, 128, 128));

    LineDraw();

    ShowInfo();
    EndScene();

    Present();

}

/****************** end of file "Render.cpp" *********************************/