// Copyright (c) 2026 OPEN CASCADE SAS
//
// This library is free software; you can redistribute it and/or modify it under
// the terms of the GNU Lesser General Public License version 2.1 as published
// by the Free Software Foundation, with special exception defined in the file
// OCCT_LGPL_EXCEPTION.txt. Consult the file LICENSE_LGPL_21.txt included in OCCT
// distribution for complete text of the license and disclaimer of any warranty.
//
// Alternatively, this file may be used under the terms of Open CASCADE
// commercial license or contractual agreement.

#include <Draw_Window.hxx>
#include <Image_AlienPixMap.hxx>
#include <TCollection_AsciiString.hxx>
#include <NCollection_Array1.hxx>
#include <gtest/gtest.h>
#include <cstdio>
#include <initializer_list>

namespace
{
class WindowGuard
{
public:
  explicit WindowGuard(HWND theWindow);
  ~WindowGuard();
  HWND Window;
};

//==================================================================================================

WindowGuard::WindowGuard(HWND theWindow)
    : Window(theWindow)
{
}

//==================================================================================================

WindowGuard::~WindowGuard()
{
  if (Window != nullptr)
  {
    DestroyWindow(Window);
  }
}

class TempFile
{
public:
  TempFile(const char* theFolder, const char* thePrefix);
  ~TempFile();
  TCollection_AsciiString Path;

private:
  char myName[MAX_PATH];
};

//==================================================================================================

TempFile::TempFile(const char* theFolder, const char* thePrefix)
    : myName{}
{
  if (GetTempFileNameA(theFolder, thePrefix, 0, myName) != 0)
  {
    Path = myName;
    Path += ".bmp";
  }
}

//==================================================================================================

TempFile::~TempFile()
{
  if (myName[0] != '\0')
  {
    std::remove(myName);
    std::remove(Path.ToCString());
  }
}

class WindowDC
{
public:
  explicit WindowDC(HWND theWindow);
  ~WindowDC();
  HDC DC;

private:
  HWND myWindow;
};

//==================================================================================================

WindowDC::WindowDC(HWND theWindow)
    : DC(GetDC(theWindow)),
      myWindow(theWindow)
{
}

//==================================================================================================

WindowDC::~WindowDC()
{
  if (DC != nullptr)
  {
    ReleaseDC(myWindow, DC);
  }
}

class SelectedPen
{
public:
  explicit SelectedPen(HDC theDC);
  ~SelectedPen();
  HPEN Pen;

private:
  HDC     myDC;
  HGDIOBJ myPrevious;
};

//==================================================================================================

SelectedPen::SelectedPen(HDC theDC)
    : Pen(CreatePen(PS_DASH, 1, RGB(90, 150, 210))),
      myDC(theDC),
      myPrevious(nullptr)
{
  if (Pen != nullptr)
  {
    myPrevious = SelectObject(myDC, Pen);
  }
}

//==================================================================================================

SelectedPen::~SelectedPen()
{
  if (Pen != nullptr)
  {
    if (myPrevious != nullptr && myPrevious != HGDI_ERROR)
    {
      SelectObject(myDC, myPrevious);
    }
    DeleteObject(Pen);
  }
}

class TestWindow : public Draw_Window
{
public:
  explicit TestWindow(HWND theWindow);
  void WExpose() override;
};

//==================================================================================================

TestWindow::TestWindow(HWND theWindow)
    : Draw_Window("test",
                  NCollection_Vec2<int>(0, 0),
                  NCollection_Vec2<int>(128, 128),
                  nullptr,
                  theWindow)
{
}

//==================================================================================================

void TestWindow::WExpose() {}

//==================================================================================================

HWND createWindow()
{
  const wchar_t* aClassName = L"OCCTDrawSegmentTest";
  WNDCLASSW      aClass     = {};
  aClass.style              = CS_OWNDC;
  aClass.lpfnWndProc        = DefWindowProcW;
  aClass.cbWndExtra         = sizeof(LONG_PTR);
  aClass.hInstance          = GetModuleHandleW(nullptr);
  aClass.lpszClassName      = aClassName;
  if (!RegisterClassW(&aClass) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
  {
    return nullptr;
  }
  return CreateWindowW(aClassName,
                       L"test",
                       WS_OVERLAPPED,
                       0,
                       0,
                       128,
                       128,
                       nullptr,
                       nullptr,
                       aClass.hInstance,
                       nullptr);
}
} // namespace

//==================================================================================================

TEST(Draw_WindowTest, SegmentBatchMatchesIndividualSegments)
{
  WindowGuard aWindow1(createWindow());
  WindowGuard aWindow2(createWindow());
  ASSERT_NE(aWindow1.Window, nullptr);
  ASSERT_NE(aWindow2.Window, nullptr);
  {
    TestWindow aBatch(aWindow1.Window);
    TestWindow aSingle(aWindow2.Window);
    aBatch.SetUseBuffer(true);
    aSingle.SetUseBuffer(true);
    NCollection_Array1<Draw_XSegment> aSegments(1, 1001);
    for (int anIndex = 0; anIndex < aSegments.Length(); ++anIndex)
    {
      const int anX = (anIndex * 17) % 160 - 16;
      const int aY  = (anIndex * 31) % 160 - 16;
      aSegments.ChangeAt(anIndex).Init(anX,
                                       aY,
                                       (anX + anIndex * 7) % 140,
                                       (aY + anIndex * 11) % 140);
    }
    char        aTempPath[MAX_PATH] = {};
    const DWORD aLength             = GetTempPathA(MAX_PATH, aTempPath);
    ASSERT_GT(aLength, 0u);
    ASSERT_LT(aLength, DWORD(MAX_PATH));
    const TempFile aFile1(aTempPath, "dw1");
    const TempFile aFile2(aTempPath, "dw2");
    ASSERT_FALSE(aFile1.Path.IsEmpty());
    ASSERT_FALSE(aFile2.Path.IsEmpty());
    for (int aMode : {3, 6})
    {
      aBatch.Clear();
      aSingle.Clear();
      aBatch.SetMode(aMode);
      aSingle.SetMode(aMode);
      aBatch.SetColor(1);
      aSingle.SetColor(1);
      aBatch.DrawSegments(&aSegments.First(), 0);
      aBatch.DrawSegments(&aSegments.First(), aSegments.Length());
      for (int anIndex = 0; anIndex < aSegments.Length(); ++anIndex)
      {
        aSingle.DrawSegments(&aSegments.At(anIndex), 1);
      }
      ASSERT_TRUE(aBatch.Save(aFile1.Path.ToCString()));
      ASSERT_TRUE(aSingle.Save(aFile2.Path.ToCString()));
      Image_AlienPixMap anImage1, anImage2;
      ASSERT_TRUE(anImage1.Load(aFile1.Path));
      ASSERT_TRUE(anImage2.Load(aFile2.Path));
      ASSERT_EQ(anImage1.SizeX(), anImage2.SizeX());
      ASSERT_EQ(anImage1.SizeY(), anImage2.SizeY());
      for (size_t aY = 0; aY < anImage1.SizeY(); ++aY)
      {
        for (size_t anX = 0; anX < anImage1.SizeX(); ++anX)
        {
          ASSERT_EQ(anImage1.PixelColor(int(anX), int(aY)), anImage2.PixelColor(int(anX), int(aY)))
            << anX << "," << aY;
        }
      }
    }
  }
}

//==================================================================================================

TEST(Draw_WindowTest, PreservesCurrentPositionWithExternalPen)
{
  WindowGuard aWindow(createWindow());
  ASSERT_NE(aWindow.Window, nullptr);
  {
    TestWindow aDraw(aWindow.Window);
    WindowDC   aWindowDC(aWindow.Window);
    HDC        aDC = aWindowDC.DC;
    ASSERT_NE(aDC, nullptr);
    aDraw.SetColor(1);
    Draw_XSegment aKnownSegment;
    aKnownSegment.Init(2, 4, 50, 70);
    MoveToEx(aDC, 3, 5, nullptr);
    aDraw.DrawSegments(&aKnownSegment, 1);
    POINT aPosition = {};
    ASSERT_TRUE(GetCurrentPositionEx(aDC, &aPosition));
    EXPECT_EQ(aPosition.x, 50);
    EXPECT_EQ(aPosition.y, 70);
    SelectedPen aPen(aDC);
    ASSERT_NE(aPen.Pen, nullptr);
    Draw_XSegment aSegments[2];
    aSegments[0].Init(2, 4, 50, 70);
    aSegments[1].Init(60, 30, 8, 12);
    MoveToEx(aDC, 3, 5, nullptr);
    aDraw.DrawSegments(aSegments, 0);
    ASSERT_TRUE(GetCurrentPositionEx(aDC, &aPosition));
    EXPECT_EQ(aPosition.x, 3);
    EXPECT_EQ(aPosition.y, 5);
    aDraw.DrawSegments(aSegments, 2);
    ASSERT_TRUE(GetCurrentPositionEx(aDC, &aPosition));
    EXPECT_EQ(aPosition.x, 8);
    EXPECT_EQ(aPosition.y, 12);
    EXPECT_EQ(GetCurrentObject(aDC, OBJ_PEN), aPen.Pen);
  }
}
