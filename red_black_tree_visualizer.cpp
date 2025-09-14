#include "red_black_tree.h"

#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <windowsx.h>

#include <stdio.h>
#include <stdlib.h>

#include <thread>

static HINSTANCE my_instance;
static HWND my_window;

static const wchar_t CLASS_NAME[] = L"RBT Visualizer";
static const wchar_t TITLE[] = L"Red Black Tree Visualizer";

static HDC my_dc;
static HBITMAP bitmap;
static HBITMAP default_bitmap;
static RECT rect;

static HPEN pen;
static HBRUSH red_brush;
static HBRUSH black_brush;
static HBRUSH red_selected_brush;
static HBRUSH black_selected_brush;

static RedBlackTree rbt;

static bool is_search;
static int search_num;

static const int LEVEL_RANGE = 84;
static const int RADIUS = 14;

static LRESULT CALLBACK WindowProcedure(HWND window, UINT message, WPARAM w_param, LPARAM l_param);
static void Input();
static void Render();
static void RenderRecursively(RedBlackTreeNode* node, const int LEVEL, const int NUMERATOR, const int DENOMINATOR, const int BLACK_CNT);

int APIENTRY wWinMain(
	_In_		HINSTANCE	instance,		// 본 실행파일의 이미지(PE)가 로드된 메모리(일부 API에서 사용)
	_In_opt_	HINSTANCE	prev_instance,	// 항상 NULL 값이 나옴. 현재는 사용되지 않음.
	_In_		LPWSTR		command_line,	// 실행 시 실행파일 이외의 인자 커맨드 라인
	_In_		int			command_show)	// 창 표시 방법
{
	UNREFERENCED_PARAMETER(prev_instance);
	UNREFERENCED_PARAMETER(command_line);

	if (AllocConsole() == 0)
	{
		return FALSE;
	}
	FILE* dummy_file;
	freopen_s(&dummy_file, "CONIN$", "r", stdin);
	freopen_s(&dummy_file, "CONOUT$", "w", stdout);

	WNDCLASSEX window_class; // Window Class
	window_class.cbSize = sizeof(WNDCLASSEX);
	/* Win 3.x */
	window_class.style = CS_HREDRAW | CS_VREDRAW;								// Window의 그리기 특성과 관련된 정보를 설정하거나 몇 가지 사용자 환경을 추가하거나 제한하는 값을 저장.
	window_class.lpfnWndProc = WindowProcedure;									// Window에 전달된 메시지를 처리하는 함수
	window_class.cbClsExtra = 0;												// 동일한 'Window Class'를 사용하는 Window들이 공유할 수 있는 메모리의 크기
	window_class.cbWndExtra = 0;												// 해당 'Window Class'를 사용하는 Window를 위한 개별 메모리의 크기
	window_class.hInstance = instance;											// Instance Handle
	window_class.hIcon = LoadIcon(NULL, IDI_APPLICATION);						// Window의 좌측 상단에 표시되는 작은 이미지에 대한 Handle
	window_class.hCursor = LoadCursor(NULL, IDC_ARROW);							// Window의 Client 영역에 마우스가 위치했을 때 사용할 마우스 커서에 대한 Handle
	window_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);	// Window 배경(Client 영역 전체)을 그릴 때 사용할 Background Brush에 대한 Handle
	window_class.lpszMenuName = NULL;											// Window가 사용할 메뉴의 이름
	window_class.lpszClassName = CLASS_NAME;									// Window Class의 이름(여기에 저장된 이름으로 'Window Class' 구별)
	/* Win 4.0 */
	window_class.hIconSm = NULL;

	RegisterClassEx(&window_class); // Window Class에 저장된 정보를 기준으로 Window Class 등록

	my_instance = instance;

	my_window = CreateWindow(
		CLASS_NAME,				// LPCWSTR lpClassName
		TITLE,					// LPCWSTR lpWindowName
		WS_OVERLAPPEDWINDOW,	// DWORD dwStyle
		CW_USEDEFAULT,			// int x
		CW_USEDEFAULT,			// int y
		CW_USEDEFAULT,			// int nWidth
		CW_USEDEFAULT,			// int nHeight
		NULL,					// HWND hWndParent
		NULL,					// HMENU hMenu
		instance,				// HINSTANCE hInstance
		NULL);					// LPVOID lpParam

	if (!my_window)
	{
		return FALSE;
	}

	ShowWindow(my_window, command_show);
	UpdateWindow(my_window);

	std::thread InputThread(Input);

	MSG msg;
	while (GetMessage(&msg, NULL, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	InputThread.join();
	FreeConsole();

	return static_cast<int>(msg.wParam);
}

LRESULT WindowProcedure(HWND window, UINT message, WPARAM w_param, LPARAM l_param)
{
	static PAINTSTRUCT ps;
	switch (message)
	{
	case WM_CREATE:
	{
		// 윈도우 생성 시 현 윈도우 크기와 동일한 dc 생성
		HDC dc = GetDC(window);
		GetClientRect(window, &rect);
		bitmap = CreateCompatibleBitmap(dc, rect.right, rect.bottom);
		my_dc = CreateCompatibleDC(dc);
		ReleaseDC(window, dc);
		default_bitmap = static_cast<HBITMAP>(SelectObject(my_dc, bitmap));

		pen = CreatePen(PS_SOLID, 5, RGB(198, 138, 18));
		red_brush = CreateSolidBrush(RGB(244, 67, 54));
		black_brush = CreateSolidBrush(RGB(32, 32, 32));
		red_selected_brush = CreateHatchBrush(HS_BDIAGONAL, RGB(244, 67, 54));
		black_selected_brush = CreateHatchBrush(HS_BDIAGONAL, RGB(64, 64, 64));
		break;
	}
	case WM_DESTROY:
	{
		DeleteObject(pen);
		DeleteObject(red_brush);
		DeleteObject(black_brush);
		DeleteObject(red_selected_brush);
		DeleteObject(black_selected_brush);

		SelectObject(my_dc, default_bitmap);
		DeleteObject(my_dc);
		DeleteObject(bitmap);

		PostQuitMessage(0);
		break;
	}
	case WM_SIZE:
	{
		SelectObject(my_dc, default_bitmap);
		DeleteObject(my_dc);
		DeleteObject(bitmap);

		HDC dc = GetDC(window);
		GetClientRect(window, &rect);
		bitmap = CreateCompatibleBitmap(dc, rect.right, rect.bottom);
		my_dc = CreateCompatibleDC(dc);
		ReleaseDC(window, dc);
		default_bitmap = static_cast<HBITMAP>(SelectObject(my_dc, bitmap));
		break;
	}
	case WM_PAINT:
	{
		PatBlt(my_dc, 0, 0, rect.right, rect.bottom, WHITENESS);

		Render();

		HDC dc = BeginPaint(window, &ps);
		BitBlt(dc, 0, 0, rect.right, rect.bottom, my_dc, 0, 0, SRCCOPY);
		EndPaint(window, &ps);
		break;
	}
	default:
		return DefWindowProc(window, message, w_param, l_param);
	}
	return 0;
}

void Input()
{
	int menu_num;
	int insert_num;
	int delete_num;
	for (;;)
	{
		printf("\n1. 랜덤 삽입\n2. 루트 삭제\n3. 삽입\n4. 삭제\n5. 검색\n입력: ");
		scanf_s("%d", &menu_num);

		is_search = false;
		switch (menu_num)
		{
		case 1:
			insert_num = rand() % 257 + 1;
			printf("%d 삽입\n", insert_num);
			rbt.Insert(insert_num);
			break;
		case 2:
			delete_num = rbt.Root()->value;
			printf("%d 삭제\n", delete_num);
			rbt.Erase(delete_num);
			break;
		case 3:
			printf("삽입할 숫자 입력: ");
			scanf_s("%d", &insert_num);
			printf("%d 삽입\n", insert_num);
			rbt.Insert(insert_num);
			break;
		case 4:
			printf("삭제할 숫자 입력: ");
			scanf_s("%d", &delete_num);
			printf("%d 삭제\n", delete_num);
			rbt.Erase(delete_num);
			break;
		case 5:
			printf("검색할 숫자 입력: ");
			scanf_s("%d", &search_num);
			printf("%d 검색\n", search_num);
			is_search = true;
			break;
		}
		InvalidateRect(my_window, nullptr, TRUE);
	}
}

void Render()
{
	if (!rbt.Root()->is_nil)
	{
		RenderRecursively(rbt.Root(), 0, 1, 2, 1);
	}
}

void RenderRecursively(RedBlackTreeNode* node, const int LEVEL, const int NUMERATOR, const int DENOMINATOR, const int BLACK_CNT)
{
	const int X = rect.right * NUMERATOR / DENOMINATOR;
	const int Y = LEVEL_RANGE * (LEVEL + 1);

	bool is_leaf = false;
	if (!node->left->is_nil)
	{
		MoveToEx(my_dc, X, Y, NULL);
		LineTo(my_dc, X - (rect.right / DENOMINATOR / 2), Y + LEVEL_RANGE);
		RenderRecursively(node->left, LEVEL + 1, NUMERATOR * 2 - 1, DENOMINATOR * 2, BLACK_CNT + node->left->is_black);
	}
	else
	{
		is_leaf = true;
	}

	if (!node->right->is_nil)
	{
		MoveToEx(my_dc, X, Y, NULL);
		LineTo(my_dc, X + (rect.right / DENOMINATOR / 2), Y + LEVEL_RANGE);
		RenderRecursively(node->right, LEVEL + 1, NUMERATOR * 2 + 1, DENOMINATOR * 2, BLACK_CNT + node->right->is_black);
	}
	else
	{
		is_leaf = true;
	}

	RECT num_rect{ X - RADIUS,Y - RADIUS,X + RADIUS,Y + RADIUS };
	COLORREF text_color;
	wchar_t num_text[16];
	swprintf_s(num_text, L"%d", node->value);
	if (is_search && node->value == search_num)
	{
		if (node->is_black)
		{
			SelectObject(my_dc, black_selected_brush);
			text_color = RGB(0, 0, 0);
		}
		else
		{
			SelectObject(my_dc, red_selected_brush);
			text_color = RGB(0, 0, 0);
		}
	}
	else
	{
		if (node->is_black)
		{
			SelectObject(my_dc, black_brush);
			text_color = RGB(223, 223, 223); // 검정의 보색
		}
		else
		{
			SelectObject(my_dc, red_brush);
			text_color = RGB(11, 188, 201); // 빨강의 보색
		}
	}
	Ellipse(my_dc, X - RADIUS, Y - RADIUS, X + RADIUS, Y + RADIUS);

	SetBkMode(my_dc, TRANSPARENT);
	SetTextColor(my_dc, text_color);
	DrawText(my_dc, num_text, -1, &num_rect, DT_SINGLELINE | DT_CENTER | DT_VCENTER);

	if (is_leaf)
	{
		RECT black_cnt_rect{ X - RADIUS,Y + RADIUS,X + RADIUS,Y + RADIUS * 3 };
		wchar_t black_cnt_text[16];
		swprintf_s(black_cnt_text, L"%d", BLACK_CNT);
		text_color = RGB(0, 0, 0);
		SetTextColor(my_dc, text_color);
		DrawText(my_dc, black_cnt_text, -1, &black_cnt_rect, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
	}
}