// Copyright (C) 2026 FarSightVNC contributors. GPL-2.0-or-later.
//
// This file is part of FarSightVNC, a modified version of TightVNC.
//
// This program is free software; you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation; either version 2 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License along
// with this program; if not, write to the Free Software Foundation, Inc.,
// 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
//
// Modified for FarSightVNC on 2026-11-12: drawSvgIcon() draws the embedded Lucide SVG icons (SvgIconCache).
// Modified for FarSightVNC on 2026-11-12: drawIconResource() draws an ICON resource of the executable.
// Modified for FarSightVNC on 2026-12-05: fillGradientRect() and filled SVG icons (brand panel of the Home page).
// Modified for FarSightVNC on 2026-12-05: gradient round rects, ellipses, Bezier paths (dotted strokes), lines, soft shadows and stroke opacity (Home page v2).
// Modified for FarSightVNC on 2026-12-05: drawParagraph() takes a text alignment (centered paragraphs of the in-tab panels).
//

#ifndef _CHROME_RENDERER_H_
#define _CHROME_RENDERER_H_

#include "util/winhdr.h"

#include <d2d1.h>
#include <dwrite.h>
#include <vector>

#include "ThemeTokens.h"

class SvgIconCache;

// Draws the window chrome (title bar, toolbar, pages) of one window with
// Direct2D and DirectWrite. Coordinates and sizes are in DIPs; the render
// target follows the DPI of the window. All calls are made on the window
// thread.
//
// Use: attach() once the window exists, resize() on WM_SIZE, setDpi() on
// WM_DPICHANGED, and in WM_PAINT beginDraw(), the draw calls, endDraw().
//
// A layered window (WS_EX_LAYERED, attachLayered()) has per-pixel alpha
// instead: it is drawn into a 32-bit bitmap that endDraw() hands to
// UpdateLayeredWindow(), so its transparent pixels show what is below and
// let the pointer through. It receives no WM_PAINT; the owner calls
// beginDraw()/endDraw() whenever its content changes.
class ChromeRenderer
{
public:
  ChromeRenderer();
  ~ChromeRenderer();

  // Binds the renderer to a window. dpi is the DPI of the window
  // (DpiUtils::getDpiForWindow); fontFamily comes from ThemeTokens. The
  // default is the light family on purpose: the typography is the same in
  // both palettes, so the renderer never has to follow the theme.
  void attach(HWND hwnd, UINT dpi, const wchar_t *fontFamily = kLightTheme.fontFamily);
  // Same for a layered popup window; resize() gives the size of the window.
  void attachLayered(HWND hwnd, UINT dpi, const wchar_t *fontFamily = kLightTheme.fontFamily);
  void setDpi(UINT dpi);
  UINT getDpi() const;
  // Client size of the window in pixels.
  void resize(UINT width, UINT height);

  float pixelsToDips(int pixels) const;
  int dipsToPixels(float dips) const;

  // Starts drawing (WM_PAINT). Returns false when Direct2D is unavailable;
  // the caller then paints with GDI and does not call endDraw().
  bool beginDraw();
  // Ends drawing. A lost device drops the render target, which is created
  // again by the next beginDraw(); the window is invalidated for that.
  void endDraw();

  void clear(ThemeColor color);
  // Clears to fully transparent pixels (layered windows).
  void clearTransparent();
  void fillRect(const D2D1_RECT_F &rect, ThemeColor color);
  // opacity is 0..1; below 1 it blends (soft shadows of layered windows).
  void fillRoundRect(const D2D1_RECT_F &rect, float radius, ThemeColor color,
                     float opacity = 1.0f);
  void drawRoundRect(const D2D1_RECT_F &rect, float radius, ThemeColor color,
                     float strokeWidth = 1.0f, float opacity = 1.0f);
  // Fills rect with a vertical linear gradient from top (its top edge) to
  // bottom (its bottom edge).
  void fillGradientRect(const D2D1_RECT_F &rect, ThemeColor top, ThemeColor bottom);
  // Fills a rounded rect (radius 0: a rect) with a linear gradient from
  // start (color from at fromOpacity) to end (color to at toOpacity).
  void fillGradientRoundRect(const D2D1_RECT_F &rect, float radius, D2D1_POINT_2F start,
                             D2D1_POINT_2F end, ThemeColor from, ThemeColor to,
                             float fromOpacity = 1.0f, float toOpacity = 1.0f);
  void fillEllipse(D2D1_POINT_2F center, float radiusX, float radiusY, ThemeColor color,
                   float opacity = 1.0f);
  void drawLine(D2D1_POINT_2F from, D2D1_POINT_2F to, ThemeColor color, float strokeWidth = 1.0f,
                float opacity = 1.0f);
  // A path of cubic Bezier segments from start: fillPath() closes and fills
  // it, strokePath() draws its outline (dotted: round dots spaced by the
  // stroke width, for a connection line).
  void fillPath(D2D1_POINT_2F start, const D2D1_BEZIER_SEGMENT *segments, size_t count,
                ThemeColor color, float opacity = 1.0f);
  void strokePath(D2D1_POINT_2F start, const D2D1_BEZIER_SEGMENT *segments, size_t count,
                  ThemeColor color, float strokeWidth, float opacity = 1.0f, bool dotted = false);
  // Soft shadow under a rounded rect: rings of color growing by blur DIPs
  // around rect moved down by offsetY, fading out, opacity in total at the
  // center. Drawn before the shape it belongs to.
  void fillShadow(const D2D1_RECT_F &rect, float radius, ThemeColor color, float opacity,
                  float blur, float offsetY);
  // Restricts the next draw calls to rect (axis-aligned, pixel edges, no
  // antialiasing) until the matching popClip(); pairs nest. Only between
  // beginDraw() and endDraw().
  void pushClip(const D2D1_RECT_F &rect);
  void popClip();
  // One line of text, vertically centered in rect, cut with an ellipsis.
  void drawText(const wchar_t *text, const D2D1_RECT_F &rect, ThemeColor color,
                float fontSize, DWRITE_FONT_WEIGHT weight = DWRITE_FONT_WEIGHT_NORMAL,
                DWRITE_TEXT_ALIGNMENT alignment = DWRITE_TEXT_ALIGNMENT_LEADING);
  // Text wrapped on as many lines as needed inside rect, from its top, not
  // trimmed (notes and descriptions of the pages).
  void drawParagraph(const wchar_t *text, const D2D1_RECT_F &rect, ThemeColor color,
                     float fontSize, DWRITE_FONT_WEIGHT weight = DWRITE_FONT_WEIGHT_NORMAL,
                     DWRITE_TEXT_ALIGNMENT alignment = DWRITE_TEXT_ALIGNMENT_LEADING);
  // Draws a short text placeholder of an icon centered in box: the fallback
  // of drawSvgIcon() and drawIconGlyph().
  void drawGlyph(const wchar_t *glyph, const D2D1_RECT_F &box, ThemeColor color);
  // Draws the Lucide icon of the RCDATA resource resourceId (third_party/lucide/)
  // in color, centered in box and scaled to it (DIPs, so at the DPI of the
  // window). filled also paints the inside of its shapes (SvgIconCache::draw).
  // Returns false and draws nothing when the system cannot draw SVG (before
  // Windows 10 1703) or the icon cannot be parsed; the caller then draws a
  // fallback glyph.
  bool drawSvgIcon(int resourceId, const D2D1_RECT_F &box, ThemeColor color,
                   bool filled = false);
  // Draws the ICON resource resourceId of the executable (the application
  // icon) centered in box and scaled to the square that fits it (DIPs, so at
  // the DPI of the window), with its own colors and alpha. Returns false and
  // draws nothing when there is no render target or the icon cannot be
  // loaded; the caller then draws a fallback.
  bool drawIconResource(int resourceId, const D2D1_RECT_F &box);
  // Draws codepoint of the system icon font (Segoe Fluent Icons on Windows
  // 11, Segoe MDL2 Assets on Windows 10) centered in box, size in DIPs.
  // Returns false and draws nothing when neither font is installed; the
  // caller then draws a placeholder with drawGlyph().
  bool drawIconGlyph(wchar_t codepoint, const D2D1_RECT_F &box, ThemeColor color, float size);
  // True when the render target is an ID2D1DeviceContext5 (Windows 10 1703
  // or later), which can draw SVG documents.
  bool supportsSvgGlyphs();

  // Text format of the cache for a size (DIPs) and weight, or 0. The cache
  // owns it; it lives as long as the renderer.
  IDWriteTextFormat *getTextFormat(float fontSize, DWRITE_FONT_WEIGHT weight);
  // Width in DIPs of one line of text, or 0 without DirectWrite.
  float measureText(const wchar_t *text, float fontSize,
                    DWRITE_FONT_WEIGHT weight = DWRITE_FONT_WEIGHT_NORMAL);

  // Height in DIPs of text wrapped at width (drawParagraph()), or 0 without
  // DirectWrite.
  float measureParagraph(const wchar_t *text, float width, float fontSize,
                         DWRITE_FONT_WEIGHT weight = DWRITE_FONT_WEIGHT_NORMAL);

  // Factories shared by every renderer of the process, created on first use
  // and kept until exit. 0 when Direct2D or DirectWrite is unavailable.
  static ID2D1Factory *getD2DFactory();
  static IDWriteFactory *getDWriteFactory();

private:
  ChromeRenderer(const ChromeRenderer &);
  ChromeRenderer &operator=(const ChromeRenderer &);

  IDWriteTextFormat *getFormat(const wchar_t *family, float fontSize, DWRITE_FONT_WEIGHT weight);
  // Layout of text wrapped at width, top aligned; the caller releases it.
  IDWriteTextLayout *createParagraphLayout(const wchar_t *text, float width, float height,
                                           float fontSize, DWRITE_FONT_WEIGHT weight);
  bool createTarget();
  void discardTarget();
  ID2D1SolidColorBrush *brush(ThemeColor color, float opacity = 1.0f);
  // Path geometry of the Bezier segments (closed or open); the caller
  // releases it. 0 on failure.
  ID2D1PathGeometry *createPath(D2D1_POINT_2F start, const D2D1_BEZIER_SEGMENT *segments,
                                size_t count, bool closed);
  bool prepareLayeredBitmap();
  void releaseLayeredBitmap();
  // Bitmap of an ICON resource at pixelSize, from the cache or loaded now;
  // 0 when it cannot be loaded. The cache owns it.
  ID2D1Bitmap *getIconBitmap(int resourceId, int pixelSize);
  ID2D1Bitmap *createIconBitmap(int resourceId, int pixelSize);
  void releaseIconBitmaps();

  struct CachedFormat
  {
    const wchar_t *family;
    int sizeKey;  // Size in 1/100 DIP.
    DWRITE_FONT_WEIGHT weight;
    IDWriteTextFormat *format;
  };
  std::vector<CachedFormat> m_formats;
  IDWriteInlineObject *m_ellipsis;

  struct CachedIcon
  {
    int resourceId;
    int pixelSize;
    // 0 when the icon could not be loaded: it is not tried again.
    ID2D1Bitmap *bitmap;
  };
  // Icons of the current target (they belong to its device, so they are
  // released with it).
  std::vector<CachedIcon> m_icons;

  HWND m_hwnd;
  UINT m_dpi;
  const wchar_t *m_fontFamily;
  // m_target is m_hwndTarget or m_dcTarget (layered), never both.
  ID2D1RenderTarget *m_target;
  ID2D1HwndRenderTarget *m_hwndTarget;
  ID2D1DCRenderTarget *m_dcTarget;
  bool m_layered;
  // Bitmap of a layered window.
  HDC m_layeredDc;
  HBITMAP m_layeredBitmap;
  HGDIOBJ m_layeredOldBitmap;
  SIZE m_layeredSize;     // Size of the window.
  SIZE m_layeredBitmapSize;
  ID2D1SolidColorBrush *m_brush;
  // Round-dot stroke of strokePath() (a factory resource: kept across
  // targets), created on first use.
  ID2D1StrokeStyle *m_dotStyle;
  // -1: not checked yet for the current target.
  int m_svgSupport;
  // Parsed SVG icons of the current target (released with it).
  SvgIconCache *m_svgIcons;
};

#endif
