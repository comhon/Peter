// Image lists, the tree view (the tree of the program of the editor) and the list view of icons (the file selection) of the Windows API.
#include "WinCtlBase.h"
#include <string.h>
#include <algorithm>
#include <set>
#include <ctype.h>
#include <map>
#include <vector>
#include <string>

using namespace petctl;

// ---------------------------------------------------------------------------------------------------------------------- image lists

struct PetImageList : PetGdi
{
	int cx, cy;
	std::vector<PetBitmap*> img;
	PetImageList() : PetGdi(GDI_IMAGELIST), cx(16), cy(16) {}
	~PetImageList() { for (size_t i = 0; i < img.size(); i++) delete img[i]; }
};

HIMAGELIST ImageList_Create(int cx, int cy, UINT, int, int)
{
	PetImageList* l = new PetImageList();
	l->cx = cx > 0 ? cx : 16; l->cy = cy > 0 ? cy : 16;
	return (HIMAGELIST)l;
}
BOOL ImageList_Destroy(HIMAGELIST h) { delete (PetImageList*)h; return TRUE; }

// the strip of pictures (and the mask: white = transparent)
int ImageList_Add(HIMAGELIST h, HBITMAP hbmp, HBITMAP hmask)
{
	PetImageList* l = (PetImageList*)h;
	PetBitmap* b = (PetBitmap*)hbmp;
	PetBitmap* mk = (PetBitmap*)hmask;
	if (!l || !b || b->w < l->cx) return -1;
	int first = (int)l->img.size();
	int n = b->w / l->cx;
	for (int k = 0; k < n; k++)
	{
		PetBitmap* p = new PetBitmap(l->cx, l->cy, 32);
		for (int y = 0; y < l->cy && y < b->h; y++)
			for (int x = 0; x < l->cx; x++)
			{
				uint32_t c = b->px[(size_t)y * b->w + k * l->cx + x] | 0xff000000u;
				if (mk && k * l->cx + x < mk->w && y < mk->h)
				{
					uint32_t mc = mk->px[(size_t)y * mk->w + k * l->cx + x];
					if ((mc & 0xffffff) != 0) c = 0;
				}
				p->px[(size_t)y * l->cx + x] = c;
			}
		l->img.push_back(p);
	}
	return first;
}
BOOL ImageList_Remove(HIMAGELIST h, int i)
{
	PetImageList* l = (PetImageList*)h;
	if (!l) return FALSE;
	if (i < 0) { for (size_t k = 0; k < l->img.size(); k++) delete l->img[k]; l->img.clear(); return TRUE; }
	if (i >= (int)l->img.size()) return FALSE;
	delete l->img[i];
	l->img.erase(l->img.begin() + i);
	return TRUE;
}

// the dragged picture is shown over the desktop (slot 10)
static PetImageList* DragList = NULL;
static int DragIndex = 0, DragHotX = 0, DragHotY = 0, DragX = 0, DragY = 0;
static bool DragShown = false;

static void DragShow()
{
	if (DragList && DragShown && DragIndex >= 0 && DragIndex < (int)DragList->img.size())
	{
		PetBitmap* b = new PetBitmap(*DragList->img[DragIndex]);
		PetOverlaySet(10, DragX - DragHotX, DragY - DragHotY, b);
	}
	else PetOverlaySet(10, 0, 0, NULL);
	PetPresentScreen();
}
BOOL ImageList_BeginDrag(HIMAGELIST h, int i, int dx, int dy) { DragList = (PetImageList*)h; DragIndex = i; DragHotX = dx; DragHotY = dy; return TRUE; }
void ImageList_EndDrag(void) { DragShown = false; DragList = NULL; PetOverlaySet(10, 0, 0, NULL); PetPresentScreen(); }
BOOL ImageList_DragEnter(HWND, int x, int y) { DragX = x; DragY = y; DragShown = true; DragShow(); return TRUE; }
BOOL ImageList_DragLeave(HWND) { DragShown = false; DragShow(); return TRUE; }
BOOL ImageList_DragMove(int x, int y) { DragX = x; DragY = y; if (DragShown) DragShow(); return TRUE; }
BOOL ImageList_SetDragCursorImage(HIMAGELIST, int, int, int) { return TRUE; }
BOOL ImageList_DragShowNolock(BOOL show) { DragShown = show != 0; DragShow(); return TRUE; }
void InitCommonControls(void) {}

static void DrawImage(PetDC* dc, PetImageList* l, int i, int x, int y, bool cut)
{
	if (!l || i < 0 || i >= (int)l->img.size()) return;
	PetBitmap* b = l->img[i];
	PetTarget t = PetDCTarget(dc);
	if (!t.px) return;
	RECT clip = dc->clip;
	PetBlend(t, dc->ox + x, dc->oy + y, b, 0, 0, b->w, b->h, clip, true);
	if (cut)
	{
		// dimmed: a checkerboard of the background color over the picture
		COLORREF bg = PetSysColor(5);
		for (int yy = 0; yy < b->h; yy++)
			for (int xx = 0; xx < b->w; xx++)
				if (((xx + yy) & 1) && (b->px[(size_t)yy * b->w + xx] >> 24)) PetFill(dc, x + xx, y + yy, 1, 1, bg);
	}
}

namespace
{
// ---------------------------------------------------------------------------------------------------------------------- the label editor

LRESULT CALLBACK LabelEditProc(HWND h, UINT m, WPARAM wp, LPARAM lp)
{
	PetWnd* w = W(h);
	WNDPROC orig = (WNDPROC)w->user;
	if (m == WM_KEYDOWN && (wp == VK_RETURN || wp == VK_ESCAPE))
	{
		PostMessage((HWND)w->parent, WM_USER + 0x201, wp == VK_ESCAPE ? 1 : 0, 0);
		return 0;
	}
	if (m == WM_CHAR && (wp == 13 || wp == 27)) return 0;
	if (m == WM_KILLFOCUS)
	{
		LRESULT r = CallWindowProc(orig, h, m, wp, lp);
		PostMessage((HWND)w->parent, WM_USER + 0x201, 0, 1);
		return r;
	}
	return CallWindowProc(orig, h, m, wp, lp);
}

// edit the label over a rectangle of the view; the window is made, subclassed and has the focus
PetWnd* MakeLabelEdit(PetWnd* view, const std::string& text, RECT rc)
{
	HWND e = CreateWindowEx(0, "EDIT", text.c_str(), WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top, (HWND)view, (HMENU)(UINT_PTR)0x7001, NULL, NULL);
	PetWnd* w = W(e);
	if (!w) return NULL;
	w->font = view->font;
	w->user = (LONG_PTR)w->proc;
	w->proc = LabelEditProc;
	SetFocus(e);
	SendMessage(e, EM_SETSEL, 0, -1);
	return w;
}

// ---------------------------------------------------------------------------------------------------------------------- tree view

struct TNode
{
	std::string text;
	bool cbText;
	int image, selImage, children;
	UINT state;
	LPARAM param;
	TNode* parent;
	std::vector<TNode*> kids;
	TNode() : cbText(false), image(0), selImage(0), children(0), state(0), param(0), parent(NULL) {}
};

struct Row { TNode* n; int depth; };

struct Tree : Ctl
{
	std::vector<TNode*> roots;
	std::set<TNode*> all;
	TNode* sel; TNode* drop; TNode* hot;
	PetImageList* il; PetImageList* sl;
	int indent;
	ScrollPart vs;
	int top;						// the first visible row
	std::vector<Row> rows;
	bool rowsDirty;
	PetWnd* edit; TNode* editNode;
	TNode* editPending;				// a click on the label of the selected item: the editing starts when it is not a double click
	PetFont* bold;
	bool dragging, rdrag; int downX, downY; TNode* downNode; bool pressed;
	int lastX, lastY;
	Tree() : sel(NULL), drop(NULL), hot(NULL), il(NULL), sl(NULL), indent(19), vs(true), top(0), rowsDirty(true), edit(NULL), editNode(NULL), editPending(NULL), bold(NULL),
		dragging(false), rdrag(false), downX(0), downY(0), downNode(NULL), pressed(false), lastX(0), lastY(0) {}
};
const HTREEITEM TV_ROOT_ = (HTREEITEM)(intptr_t)(int)0xFFFF0000, TV_FIRST_ = (HTREEITEM)(intptr_t)(int)0xFFFF0001, TV_LAST_ = (HTREEITEM)(intptr_t)(int)0xFFFF0002, TV_SORT_ = (HTREEITEM)(intptr_t)(int)0xFFFF0003;

bool Valid(Tree* t, HTREEITEM h) { return h && t->all.count((TNode*)h); }

void Flatten(Tree* t, TNode* n, int depth)
{
	Row r = { n, depth };
	t->rows.push_back(r);
	if ((n->state & TVIS_EXPANDED) && !n->kids.empty()) for (size_t i = 0; i < n->kids.size(); i++) Flatten(t, n->kids[i], depth + 1);
}
void Rows(Tree* t)
{
	if (!t->rowsDirty) return;
	t->rowsDirty = false;
	t->rows.clear();
	for (size_t i = 0; i < t->roots.size(); i++) Flatten(t, t->roots[i], 0);
}
int RowOf(Tree* t, TNode* n)
{
	Rows(t);
	for (size_t i = 0; i < t->rows.size(); i++) if (t->rows[i].n == n) return (int)i;
	return -1;
}
int RowH(PetWnd* w, Tree* t)
{
	int h = TextH(FontOf(w)) + 3;
	if (t->il && t->il->cy + 2 > h) h = t->il->cy + 2;
	if (t->sl && t->sl->cy + 2 > h) h = t->sl->cy + 2;
	return h;
}
bool HasChildren(TNode* n) { return !n->kids.empty() || n->children > 0; }

std::string TextOf(PetWnd* w, Tree* t, TNode* n)
{
	if (!n->cbText) return n->text;
	char buf[260];
	buf[0] = 0;
	NMTVDISPINFO di;
	memset(&di, 0, sizeof(di));
	di.item.mask = TVIF_TEXT; di.item.hItem = (HTREEITEM)n; di.item.pszText = buf; di.item.cchTextMax = 260; di.item.lParam = n->param; di.item.state = n->state;
	PetSendNotify(w, TVN_GETDISPINFO, &di);
	return di.item.pszText ? di.item.pszText : "";
}

void Callback(PetWnd* w, Tree* t, TNode* n, int* img, int* simg)
{
	*img = n->image; *simg = n->selImage;
	if (n->image == I_IMAGECALLBACK || n->selImage == I_IMAGECALLBACK)
	{
		NMTVDISPINFO di;
		memset(&di, 0, sizeof(di));
		di.item.mask = TVIF_IMAGE | TVIF_SELECTEDIMAGE; di.item.hItem = (HTREEITEM)n; di.item.lParam = n->param; di.item.state = n->state;
		di.item.iImage = 0; di.item.iSelectedImage = 0;
		PetSendNotify(w, TVN_GETDISPINFO, &di);
		if (n->image == I_IMAGECALLBACK) *img = di.item.iImage;
		if (n->selImage == I_IMAGECALLBACK) *simg = di.item.iSelectedImage;
	}
}

struct Geo { int cw, ch, rh, vis; };
Geo GeoOf(PetWnd* w, Tree* t)
{
	Geo g;
	PetClientSize(w, &g.cw, &g.ch);
	g.rh = RowH(w, t);
	g.vis = g.ch / g.rh;
	if (g.vis < 1) g.vis = 1;
	return g;
}

void Bar(PetWnd* w, Tree* t)
{
	Rows(t);
	Geo g = GeoOf(w, t);
	int n = (int)t->rows.size();
	if (t->top > n - g.vis) t->top = std::max(0, n - g.vis);
	t->vs.r.left = g.cw - 16; t->vs.r.right = g.cw; t->vs.r.top = 0; t->vs.r.bottom = g.ch;
	t->vs.min = 0; t->vs.max = n - 1; t->vs.page = g.vis; t->vs.pos = t->top;
}
bool ShowBar(PetWnd* w, Tree* t) { Rows(t); Geo g = GeoOf(w, t); return (int)t->rows.size() > g.vis; }

int LabelX(Tree* t, int depth, bool linesAtRoot)
{
	int x = t->indent * (depth + (linesAtRoot ? 1 : 0));
	return x;
}

struct Layout { int btnX, stateX, imgX, textX; };
Layout LayoutOf(PetWnd* w, Tree* t, int depth, int rowStateIdx)
{
	Layout l;
	bool lar = (w->style & TVS_LINESATROOT) != 0 || (w->style & TVS_HASBUTTONS);
	int x = LabelX(t, depth, lar);
	l.btnX = x - t->indent / 2;
	l.stateX = x;
	int sw = (t->sl && rowStateIdx > 0) ? t->sl->cx + 2 : 0;
	l.imgX = x + sw;
	int iw = t->il ? t->il->cx + 2 : 0;
	l.textX = l.imgX + iw;
	return l;
}

int StateIdx(TNode* n) { return (int)((n->state & TVIS_STATEIMAGEMASK) >> 12); }

void Redraw(PetWnd* w) { PetInvalidate(w, NULL, true); }

void ScrollTo(PetWnd* w, Tree* t, int row)
{
	Rows(t);
	Geo g = GeoOf(w, t);
	int n = (int)t->rows.size();
	int max = std::max(0, n - g.vis);
	t->top = std::max(0, std::min(max, row));
	Redraw(w);
}

void EnsureRow(PetWnd* w, Tree* t, int r)
{
	Geo g = GeoOf(w, t);
	if (r < t->top) ScrollTo(w, t, r);
	else if (r >= t->top + g.vis) ScrollTo(w, t, r - g.vis + 1);
}

bool Expand(PetWnd* w, Tree* t, TNode* n, int action, bool notify)
{
	bool isExp = (n->state & TVIS_EXPANDED) != 0;
	bool want = action == TVE_EXPAND ? true : action == TVE_COLLAPSE ? false : !isExp;
	if (want == isExp) return true;
	if (want && n->kids.empty() && n->children <= 0) return true;
	if (notify)
	{
		NMTREEVIEW nm;
		memset(&nm, 0, sizeof(nm));
		nm.action = want ? TVE_EXPAND : TVE_COLLAPSE;
		nm.itemNew.mask = TVIF_HANDLE | TVIF_PARAM | TVIF_STATE; nm.itemNew.hItem = (HTREEITEM)n; nm.itemNew.lParam = n->param; nm.itemNew.state = n->state;
		PetWnd* p = w->parent;
		nm.hdr.hwndFrom = (HWND)w; nm.hdr.idFrom = w->id; nm.hdr.code = TVN_ITEMEXPANDING;
		LRESULT r = p ? SendMessage((HWND)p, WM_NOTIFY, (WPARAM)w->id, (LPARAM)&nm) : 0;
		if (r) return false;
	}
	if (want) n->state |= TVIS_EXPANDED; else n->state &= ~TVIS_EXPANDED;
	t->rowsDirty = true;
	if (!want && t->sel)
	{
		// the selection inside of the collapsed item goes to the item
		for (TNode* p = t->sel->parent; p; p = p->parent) if (p == n) { t->sel = n; break; }
	}
	if (notify)
	{
		NMTREEVIEW nm;
		memset(&nm, 0, sizeof(nm));
		nm.action = want ? TVE_EXPAND : TVE_COLLAPSE;
		nm.itemNew.mask = TVIF_HANDLE | TVIF_PARAM | TVIF_STATE; nm.itemNew.hItem = (HTREEITEM)n; nm.itemNew.lParam = n->param; nm.itemNew.state = n->state;
		PetSendNotify(w, TVN_ITEMEXPANDED, &nm);
	}
	Redraw(w);
	return true;
}

void SelectNode(PetWnd* w, Tree* t, TNode* n, bool notify)
{
	if (n == t->sel) return;
	TNode* old = t->sel;
	if (notify)
	{
		NMTREEVIEW nm;
		memset(&nm, 0, sizeof(nm));
		nm.action = TVC_UNKNOWN;
		if (old) { nm.itemOld.mask = TVIF_HANDLE | TVIF_PARAM; nm.itemOld.hItem = (HTREEITEM)old; nm.itemOld.lParam = old->param; }
		if (n) { nm.itemNew.mask = TVIF_HANDLE | TVIF_PARAM; nm.itemNew.hItem = (HTREEITEM)n; nm.itemNew.lParam = n->param; }
		nm.hdr.hwndFrom = (HWND)w; nm.hdr.idFrom = w->id; nm.hdr.code = TVN_SELCHANGING;
		if (w->parent && SendMessage((HWND)w->parent, WM_NOTIFY, (WPARAM)w->id, (LPARAM)&nm)) return;
	}
	t->sel = n;
	if (n)
	{
		// a hidden item shows its parents
		for (TNode* p = n->parent; p; p = p->parent) if (!(p->state & TVIS_EXPANDED)) { p->state |= TVIS_EXPANDED; t->rowsDirty = true; }
		int r = RowOf(t, n);
		if (r >= 0) EnsureRow(w, t, r);
	}
	Redraw(w);
	if (notify)
	{
		NMTREEVIEW nm;
		memset(&nm, 0, sizeof(nm));
		nm.action = TVC_UNKNOWN;
		if (old) { nm.itemOld.mask = TVIF_HANDLE | TVIF_PARAM | TVIF_STATE; nm.itemOld.hItem = (HTREEITEM)old; nm.itemOld.lParam = old->param; nm.itemOld.state = old->state; }
		if (n) { nm.itemNew.mask = TVIF_HANDLE | TVIF_PARAM | TVIF_STATE; nm.itemNew.hItem = (HTREEITEM)n; nm.itemNew.lParam = n->param; nm.itemNew.state = n->state; }
		PetSendNotify(w, TVN_SELCHANGED, &nm);
	}
}

void FreeNode(Tree* t, TNode* n)
{
	for (size_t i = 0; i < n->kids.size(); i++) FreeNode(t, n->kids[i]);
	t->all.erase(n);
	if (t->sel == n) t->sel = NULL;
	if (t->drop == n) t->drop = NULL;
	delete n;
}

void DeleteNode(PetWnd* w, Tree* t, TNode* n)
{
	std::vector<TNode*>& v = n->parent ? n->parent->kids : t->roots;
	v.erase(std::remove(v.begin(), v.end(), n), v.end());
	TNode* par = n->parent;
	// the selection moves to the neighbor
	bool hadSel = false;
	if (t->sel)
	{
		for (TNode* p = t->sel; p; p = p->parent) if (p == n) { hadSel = true; break; }
	}
	FreeNode(t, n);
	if (par && par->kids.empty() && par->children == 0) par->state &= ~TVIS_EXPANDED;
	t->rowsDirty = true;
	if (hadSel) { t->sel = NULL; }
	Redraw(w);
}

HTREEITEM Insert(PetWnd* w, Tree* t, const TVINSERTSTRUCT* is)
{
	TNode* n = new TNode();
	const TVITEM& it = is->item;
	if (it.mask & TVIF_TEXT)
	{
		if (it.pszText == LPSTR_TEXTCALLBACK) n->cbText = true; else n->text = it.pszText ? it.pszText : "";
	}
	if (it.mask & TVIF_IMAGE) n->image = it.iImage;
	if (it.mask & TVIF_SELECTEDIMAGE) n->selImage = it.iSelectedImage;
	if (it.mask & TVIF_CHILDREN) n->children = it.cChildren;
	if (it.mask & TVIF_PARAM) n->param = it.lParam;
	if (it.mask & TVIF_STATE) n->state = (n->state & ~it.stateMask) | (it.state & it.stateMask);
	TNode* par = (is->hParent == TV_ROOT_ || !is->hParent) ? NULL : (TNode*)is->hParent;
	if (par && !t->all.count(par)) { delete n; return NULL; }
	n->parent = par;
	std::vector<TNode*>& v = par ? par->kids : t->roots;
	size_t pos = v.size();
	HTREEITEM after = is->hInsertAfter;
	if (after == TV_FIRST_) pos = 0;
	else if (after == TV_SORT_)
	{
		pos = 0;
		while (pos < v.size() && strcasecmp(v[pos]->text.c_str(), n->text.c_str()) < 0) pos++;
	}
	else if (after && after != TV_LAST_)
	{
		for (size_t i = 0; i < v.size(); i++) if (v[i] == (TNode*)after) { pos = i + 1; break; }
	}
	v.insert(v.begin() + pos, n);
	t->all.insert(n);
	t->rowsDirty = true;
	Redraw(w);
	return (HTREEITEM)n;
}

void DrawDots(PetDC* dc, int x, int y, int len, bool vert)
{
	COLORREF c = PetSysColor(16);
	for (int i = 0; i < len; i += 2) { if (vert) PetFill(dc, x, y + i, 1, 1, c); else PetFill(dc, x + i, y, 1, 1, c); }
}

struct Hit { TNode* n; int part; };
enum { H_NONE, H_BUTTON, H_STATE, H_ICON, H_LABEL, H_INDENT, H_RIGHT };

int LabelWidth(PetWnd* w, Tree* t, TNode* n)
{
	PetFont* f = FontOf(w);
	if ((n->state & TVIS_BOLD) && t->bold) f = t->bold;
	return TextW(f, TextOf(w, t, n)) + 4;
}

Hit HitTestAt(PetWnd* w, Tree* t, int x, int y)
{
	Hit h = { NULL, H_NONE };
	Rows(t);
	Geo g = GeoOf(w, t);
	if (y < 0) return h;
	int r = t->top + y / g.rh;
	if (r >= (int)t->rows.size()) return h;
	TNode* n = t->rows[r].n;
	h.n = n;
	int depth = t->rows[r].depth;
	Layout l = LayoutOf(w, t, depth, StateIdx(n));
	int tw = LabelWidth(w, t, n);
	if (HasChildren(n) && (w->style & TVS_HASBUTTONS) && x >= l.btnX - 5 && x <= l.btnX + 5) h.part = H_BUTTON;
	else if (x < l.stateX) h.part = H_INDENT;
	else if (x < l.imgX) h.part = H_STATE;
	else if (x < l.textX) h.part = H_ICON;
	else if (x < l.textX + tw) h.part = H_LABEL;
	else h.part = H_RIGHT;
	return h;
}

RECT ItemRect(PetWnd* w, Tree* t, TNode* n, bool textOnly, bool* visible)
{
	RECT rc = { 0, 0, 0, 0 };
	int r = RowOf(t, n);
	Geo g = GeoOf(w, t);
	*visible = r >= t->top && r < t->top + g.vis + 1 && r >= 0;
	if (r < 0) { *visible = false; return rc; }
	Layout l = LayoutOf(w, t, t->rows[r].depth, StateIdx(n));
	int y = (r - t->top) * g.rh;
	int tw = LabelWidth(w, t, n);
	rc.top = y; rc.bottom = y + g.rh;
	if (textOnly) { rc.left = l.textX; rc.right = l.textX + tw; }
	else { rc.left = l.stateX; rc.right = l.textX + tw; }
	return rc;
}

void EndEdit(PetWnd* w, Tree* t, bool cancel)
{
	if (!t->edit) return;
	PetWnd* e = t->edit;
	TNode* n = t->editNode;
	t->edit = NULL; t->editNode = NULL;
	char buf[260];
	buf[0] = 0;
	if (!cancel) SendMessage((HWND)e, WM_GETTEXT, 259, (LPARAM)buf);
	NMTVDISPINFO di;
	memset(&di, 0, sizeof(di));
	di.item.mask = TVIF_TEXT; di.item.hItem = (HTREEITEM)n; di.item.lParam = n ? n->param : 0;
	di.item.pszText = cancel ? NULL : buf; di.item.cchTextMax = 260;
	DestroyWindow((HWND)e);
	if (PetWndValid(w)) SetFocus((HWND)w);
	LRESULT r = 0;
	if (w->parent) { di.hdr.hwndFrom = (HWND)w; di.hdr.idFrom = w->id; di.hdr.code = TVN_ENDLABELEDIT; r = SendMessage((HWND)w->parent, WM_NOTIFY, (WPARAM)w->id, (LPARAM)&di); }
	if (r && !cancel && n && t->all.count(n) && !n->cbText) n->text = buf;
	Redraw(w);
}

void BeginEdit(PetWnd* w, Tree* t, TNode* n)
{
	if (!t->all.count(n)) return;
	EndEdit(w, t, true);
	NMTVDISPINFO di;
	memset(&di, 0, sizeof(di));
	di.item.mask = TVIF_TEXT | TVIF_PARAM; di.item.hItem = (HTREEITEM)n; di.item.lParam = n->param;
	std::string txt = TextOf(w, t, n);
	di.item.pszText = (char*)txt.c_str();
	di.hdr.hwndFrom = (HWND)w; di.hdr.idFrom = w->id; di.hdr.code = TVN_BEGINLABELEDIT;
	int r = RowOf(t, n);
	if (r >= 0) EnsureRow(w, t, r);
	bool vis;
	RECT rc = ItemRect(w, t, n, true, &vis);
	rc.left -= 2; rc.right += 40; rc.top--; rc.bottom++;
	Geo g = GeoOf(w, t);
	if (rc.right > g.cw - 2) rc.right = g.cw - 2;
	if (rc.right - rc.left < 60) rc.right = rc.left + 60;
	// as in Windows the edit control exists when the owner is told (it asks for it with TVM_GETEDITCONTROL); the owner can refuse
	t->edit = MakeLabelEdit(w, txt, rc);
	t->editNode = n;
	if (w->parent && SendMessage((HWND)w->parent, WM_NOTIFY, (WPARAM)w->id, (LPARAM)&di))
	{
		PetWnd* e = t->edit;
		t->edit = NULL; t->editNode = NULL;
		if (e) DestroyWindow((HWND)e);
		SetFocus((HWND)w);
		Redraw(w);
	}
}

void TreePaint(PetWnd* w, Tree* t)
{
	PAINTSTRUCT ps;
	HDC h = BeginPaint((HWND)w, &ps);
	PetDC* dc = (PetDC*)h;
	Rows(t);
	Bar(w, t);
	Geo g = GeoOf(w, t);
	bool bar = (int)t->rows.size() > g.vis;
	int vw = g.cw - (bar ? 16 : 0);
	RECT all = { 0, 0, g.cw, g.ch };
	Rect(dc, all, PetSysColor(5));
	PetFont* f = FontOf(w);
	bool focus = PetFocus == w || (t->edit && PetFocus == t->edit);
	bool skin = PetSkinOn();
	bool lines = (w->style & TVS_HASLINES) != 0, buttons = (w->style & TVS_HASBUTTONS) != 0;
	bool lar = (w->style & TVS_LINESATROOT) != 0 || buttons;
	if (skin) lines = false;
	for (int k = 0; k < g.vis + 1; k++)
	{
		int r = t->top + k;
		if (r >= (int)t->rows.size()) break;
		TNode* n = t->rows[r].n;
		int depth = t->rows[r].depth;
		int y = k * g.rh;
		Layout l = LayoutOf(w, t, depth, StateIdx(n));
		int cy = y + g.rh / 2;
		// the lines
		if (lines)
		{
			bool last = true;
			std::vector<TNode*>& sib = n->parent ? n->parent->kids : t->roots;
			if (!sib.empty() && sib.back() != n) last = false;
			bool first = !n->parent && t->roots.size() > 0 && t->roots[0] == n;
			int x0 = l.btnX;
			if (depth > 0 || lar)
			{
				DrawDots(dc, x0, y + (first && depth == 0 ? cy - y : 0), (last ? cy - y : g.rh) - (first && depth == 0 ? cy - y : 0), true);
				DrawDots(dc, x0, cy, l.stateX - x0 - 1, false);
			}
			// the lines of the ancestors that have later siblings
			TNode* a = n->parent;
			int d = depth - 1;
			while (a && d >= 0)
			{
				std::vector<TNode*>& as = a->parent ? a->parent->kids : t->roots;
				if (!as.empty() && as.back() != a)
				{
					int ax = LabelX(t, d, lar) - t->indent / 2;
					DrawDots(dc, ax, y, g.rh, true);
				}
				a = a->parent; d--;
			}
		}
		if (buttons && HasChildren(n) && (depth > 0 || lar))
		{
			int bx = l.btnX - 4, by = cy - 4;
			if (skin) PetChevron(dc, bx + 4, cy, 3, (n->state & TVIS_EXPANDED) ? 1 : 3, PetSkinColor(SK_ONVAR));
			else
			{
			PetFill(dc, bx, by, 9, 9, PetSysColor(5));
			RECT br = { bx, by, bx + 9, by + 9 };
			Frame1(dc, br, PetSysColor(16));
			PetFill(dc, bx + 2, cy, 5, 1, PetSysColor(8));
			if (!(n->state & TVIS_EXPANDED)) PetFill(dc, bx + 4, by + 2, 1, 5, PetSysColor(8));
			}
		}
		// the pictures
		bool isSel = n == t->sel;
		if (skin && (isSel || n == t->drop) && !(t->editNode == n))
		{
			// the Material look: the whole row of the chosen item is a rounded patch (under the pictures and the text)
			if (focus || n == t->drop) PetRoundFill(dc, 1, y + 1, vw - 2, g.rh - 2, 6, PetSkinColor(SK_SECCONT));
			else if (w->style & TVS_SHOWSELALWAYS) PetRoundFill(dc, 1, y + 1, vw - 2, g.rh - 2, 6, PetSkinColor(SK_HIGH));
		}
		int si = StateIdx(n);
		if (t->sl && si > 0) DrawImage(dc, t->sl, si, l.stateX, cy - t->sl->cy / 2, false);
		if (t->il)
		{
			int img, simg;
			Callback(w, t, n, &img, &simg);
			DrawImage(dc, t->il, (isSel || n == t->drop) ? simg : img, l.imgX, cy - t->il->cy / 2, (n->state & TVIS_CUT) != 0);
		}
		// the text
		PetFont* tf = f;
		if ((n->state & TVIS_BOLD) && t->bold) tf = t->bold;
		std::string txt = TextOf(w, t, n);
		int tw = TextW(tf, txt) + 4;
		RECT tr = { l.textX, y + 1, l.textX + tw, y + g.rh - 1 };
		bool hi = (isSel || n == t->drop) && !(t->editNode == n);
		COLORREF fg = PetSysColor(8);
		if (hi)
		{
			if (skin)
			{
				// (the patch was drawn before the pictures)
				if (focus || n == t->drop) fg = PetSkinColor(SK_ONSECCONT);
				else if (!(w->style & TVS_SHOWSELALWAYS)) hi = false;
			}
			else
			if (focus || n == t->drop) { Rect(dc, tr, PetSysColor(13)); fg = PetSysColor(14); }
			else if (w->style & TVS_SHOWSELALWAYS) { Rect(dc, tr, PetSysColor(15)); }
			else hi = false;
		}
		if ((n->state & TVIS_CUT) && !hi) fg = PetSysColor(17);
		RECT clip = { 0, 0, vw, g.ch };
		if (!(t->editNode == n)) DrawStrClip(dc, tf, l.textX + 2, y + (g.rh - TextH(tf)) / 2, txt, fg, clip);
		if (isSel && focus && !(t->editNode == n) && !skin) Dotted(dc, tr);
	}
	if (bar) { t->vs.enabled = w->enabled; t->vs.Draw(dc); }
	EndPaint((HWND)w, &ps);
}

TNode* NextVisible(Tree* t, TNode* n, int d)
{
	Rows(t);
	int r = RowOf(t, n);
	if (r < 0) return NULL;
	r += d;
	if (r < 0 || r >= (int)t->rows.size()) return NULL;
	return t->rows[r].n;
}

TNode* FirstVisible(PetWnd* w, Tree* t)
{
	Rows(t);
	return t->top < (int)t->rows.size() ? t->rows[t->top].n : NULL;
}

void NotifyClick(PetWnd* w, UINT code) { NMHDR nm; memset(&nm, 0, sizeof(nm)); PetSendNotify(w, code, &nm); }

LRESULT CALLBACK TreeProc(HWND hw, UINT m, WPARAM wp, LPARAM lp)
{
	PetWnd* w = W(hw);
	Tree* t = State<Tree>(w);
	if (!t && m != WM_NCCREATE) return DefWindowProc(hw, m, wp, lp);
	switch (m)
	{
	case WM_NCCREATE: w->ctl = new Tree(); return 1;
	case WM_CREATE: { PetFont* b = new PetFont(*FontOf(w)); b->style |= 1; b->lf.lfWeight = 700; t->bold = b; return 0; }
	case WM_SETFONT: w->font = (PetFont*)wp; { PetFont* b = new PetFont(*FontOf(w)); b->style |= 1; b->lf.lfWeight = 700; delete t->bold; t->bold = b; } Redraw(w); return 0;
	case WM_ERASEBKGND: return 1;
	case WM_ENABLE: case WM_SETFOCUS: case WM_KILLFOCUS:
		if (m == WM_SETFOCUS) NotifyClick(w, NM_SETFOCUS);
		if (m == WM_KILLFOCUS) NotifyClick(w, NM_KILLFOCUS);
		Redraw(w); return 0;
	case WM_SIZE: Bar(w, t); return 0;
	case WM_GETDLGCODE: return DLGC_WANTARROWS | DLGC_WANTCHARS;
	case WM_PAINT: TreePaint(w, t); return 0;
	case WM_USER + 0x201: if (t->edit) EndEdit(w, t, wp != 0 || lp == 2); return 0;
	case WM_MOUSEWHEEL: ScrollTo(w, t, t->top + ((short)HIWORD(wp) > 0 ? -3 : 3)); return 0;
	case WM_TIMER:
		if (wp == PETTM_EDITLABEL)
		{
			KillTimer(hw, PETTM_EDITLABEL);
			TNode* n = t->editPending;
			t->editPending = NULL;
			if (n && t->all.count(n) && t->sel == n && !t->edit && !t->pressed) BeginEdit(w, t, n);
			return 0;
		}
		if (wp == PETTM_REPEAT && t->vs.part)
		{
			int code;
			SetTimer(hw, PETTM_REPEAT, 60, NULL);
			if (t->vs.Repeat(t->lastX, t->lastY, &code)) ScrollTo(w, t, t->vs.pos);
		}
		return 0;
	case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: case WM_RBUTTONDOWN:
	{
		int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
		t->lastX = x; t->lastY = y;
		SetFocus(hw);
		if (t->edit) EndEdit(w, t, false);
		Bar(w, t);
		if (m != WM_RBUTTONDOWN && ShowBar(w, t) && In(t->vs.r, x, y))
		{
			int code;
			SetCapture(hw);
			if (t->vs.Down(x, y, &code)) ScrollTo(w, t, t->vs.pos);
			if (t->vs.part && t->vs.part != 3) SetTimer(hw, PETTM_REPEAT, 400, NULL);
			Redraw(w);
			return 0;
		}
		Hit h = HitTestAt(w, t, x, y);
		if (m == WM_RBUTTONDOWN) { NotifyClick(w, NM_RCLICK); }
		else NotifyClick(w, m == WM_LBUTTONDBLCLK ? NM_DBLCLK : NM_CLICK);
		if (!h.n) return 0;
		if (h.part == H_BUTTON) { Expand(w, t, h.n, TVE_TOGGLE, true); return 0; }
		// Windows: a click on the label of the item that is selected already starts the editing of the label (after the time of a double click)
		bool again = m == WM_LBUTTONDOWN && h.part == H_LABEL && t->sel == h.n && (w->style & TVS_EDITLABELS);
		KillTimer(hw, PETTM_EDITLABEL);
		t->editPending = NULL;
		if (again) { t->editPending = h.n; SetTimer(hw, PETTM_EDITLABEL, 600, NULL); }
		if (m != WM_LBUTTONDBLCLK || true) SelectNode(w, t, h.n, true);
		if (m == WM_LBUTTONDBLCLK && (h.part == H_ICON || h.part == H_LABEL || h.part == H_STATE) && HasChildren(h.n)) Expand(w, t, h.n, TVE_TOGGLE, true);
		t->pressed = true; t->downX = x; t->downY = y; t->downNode = h.n; t->rdrag = m == WM_RBUTTONDOWN;
		SetCapture(hw);
		return 0;
	}
	case WM_MOUSEMOVE:
	{
		int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
		t->lastX = x; t->lastY = y;
		if (t->vs.part == 3) { int code; if (t->vs.Move(x, y, &code)) ScrollTo(w, t, t->vs.pos); return 0; }
		if (t->pressed && t->downNode && t->all.count(t->downNode) && (abs(x - t->downX) > 3 || abs(y - t->downY) > 3))
		{
			t->pressed = false;
			NMTREEVIEW nm;
			memset(&nm, 0, sizeof(nm));
			nm.itemNew.mask = TVIF_HANDLE | TVIF_PARAM; nm.itemNew.hItem = (HTREEITEM)t->downNode; nm.itemNew.lParam = t->downNode->param;
			nm.ptDrag.x = t->downX; nm.ptDrag.y = t->downY;
			ReleaseCapture();
			PetSendNotify(w, t->rdrag ? TVN_BEGINRDRAG : TVN_BEGINDRAG, &nm);
		}
		return 0;
	}
	case WM_LBUTTONUP: case WM_RBUTTONUP:
		if (t->vs.part) { t->vs.Up(); KillTimer(hw, PETTM_REPEAT); Redraw(w); }
		t->pressed = false;
		ReleaseCapture();
		return 0;
	case WM_CAPTURECHANGED: t->pressed = false; t->vs.Up(); KillTimer(hw, PETTM_REPEAT); return 0;
	case WM_KEYDOWN:
	{
		if (t->edit) return 0;
		Rows(t);
		Geo g = GeoOf(w, t);
		TNode* s = t->sel;
		if (wp == VK_RETURN) { NotifyClick(w, NM_RETURN); return 0; }
		if (wp == VK_F2 && (w->style & TVS_EDITLABELS) && s) { BeginEdit(w, t, s); return 0; }
		if (!s) { if (!t->rows.empty() && (wp == VK_DOWN || wp == VK_UP || wp == VK_HOME || wp == VK_END)) SelectNode(w, t, t->rows[0].n, true); return 0; }
		int r = RowOf(t, s);
		if (r < 0) return 0;
		int nr = r;
		switch (wp)
		{
		case VK_UP: nr = r - 1; break;
		case VK_DOWN: nr = r + 1; break;
		case VK_PRIOR: nr = r - (g.vis - 1); break;
		case VK_NEXT: nr = r + (g.vis - 1); break;
		case VK_HOME: nr = 0; break;
		case VK_END: nr = (int)t->rows.size() - 1; break;
		case VK_RIGHT:
			if (HasChildren(s) && !(s->state & TVIS_EXPANDED)) { Expand(w, t, s, TVE_EXPAND, true); return 0; }
			if (!s->kids.empty() && (s->state & TVIS_EXPANDED)) nr = r + 1;
			break;
		case VK_LEFT:
			if (HasChildren(s) && (s->state & TVIS_EXPANDED)) { Expand(w, t, s, TVE_COLLAPSE, true); return 0; }
			if (s->parent) { SelectNode(w, t, s->parent, true); return 0; }
			break;
		case VK_ADD: Expand(w, t, s, TVE_EXPAND, true); return 0;
		case VK_SUBTRACT: Expand(w, t, s, TVE_COLLAPSE, true); return 0;
		default: return 0;
		}
		nr = std::max(0, std::min((int)t->rows.size() - 1, nr));
		if (nr != r) SelectNode(w, t, t->rows[nr].n, true);
		return 0;
	}
	case TVM_INSERTITEM: return (LRESULT)Insert(w, t, (const TVINSERTSTRUCT*)lp);
	case TVM_DELETEITEM:
		if ((HTREEITEM)lp == TV_ROOT_)
		{
			std::vector<TNode*> r = t->roots;
			t->roots.clear();
			for (size_t i = 0; i < r.size(); i++) FreeNode(t, r[i]);
			t->sel = NULL; t->drop = NULL; t->rowsDirty = true; t->top = 0;
			Redraw(w);
			return TRUE;
		}
		if (!Valid(t, (HTREEITEM)lp)) return FALSE;
		DeleteNode(w, t, (TNode*)lp);
		return TRUE;
	case TVM_EXPAND: if (!Valid(t, (HTREEITEM)lp)) return FALSE; return Expand(w, t, (TNode*)lp, (int)wp, true);
	case TVM_GETCOUNT: return (LRESULT)t->all.size();
	case TVM_GETINDENT: return t->indent;
	case TVM_SETINDENT: t->indent = (int)wp < 5 ? 5 : (int)wp; Redraw(w); return 0;
	case TVM_GETIMAGELIST: return (LRESULT)(wp == TVSIL_STATE ? t->sl : t->il);
	case TVM_SETIMAGELIST:
	{
		PetImageList** slot = wp == TVSIL_STATE ? &t->sl : &t->il;
		PetImageList* old = *slot;
		*slot = (PetImageList*)lp;
		Redraw(w);
		return (LRESULT)old;
	}
	case TVM_GETNEXTITEM:
	{
		TNode* n = (TNode*)lp;
		switch (wp)
		{
		case TVGN_ROOT: return (LRESULT)(t->roots.empty() ? NULL : t->roots[0]);
		case TVGN_CARET: return (LRESULT)t->sel;
		case TVGN_DROPHILITE: return (LRESULT)t->drop;
		case TVGN_FIRSTVISIBLE: return (LRESULT)FirstVisible(w, t);
		case TVGN_NEXTVISIBLE: return Valid(t, (HTREEITEM)lp) ? (LRESULT)NextVisible(t, n, 1) : 0;
		case TVGN_PREVIOUSVISIBLE: return Valid(t, (HTREEITEM)lp) ? (LRESULT)NextVisible(t, n, -1) : 0;
		}
		if (!Valid(t, (HTREEITEM)lp)) return 0;
		std::vector<TNode*>& sib = n->parent ? n->parent->kids : t->roots;
		size_t i = std::find(sib.begin(), sib.end(), n) - sib.begin();
		switch (wp)
		{
		case TVGN_NEXT: return (LRESULT)(i + 1 < sib.size() ? sib[i + 1] : NULL);
		case TVGN_PREVIOUS: return (LRESULT)(i > 0 ? sib[i - 1] : NULL);
		case TVGN_PARENT: return (LRESULT)n->parent;
		case TVGN_CHILD: return (LRESULT)(n->kids.empty() ? NULL : n->kids[0]);
		}
		return 0;
	}
	case TVM_SELECTITEM:
	{
		TNode* n = (TNode*)lp;
		if (n && !Valid(t, (HTREEITEM)lp)) return FALSE;
		switch (wp)
		{
		case TVGN_CARET: SelectNode(w, t, n, true); return TRUE;
		case TVGN_DROPHILITE: t->drop = n; Redraw(w); return TRUE;
		case TVGN_FIRSTVISIBLE:
			if (n) { for (TNode* p = n->parent; p; p = p->parent) if (!(p->state & TVIS_EXPANDED)) { p->state |= TVIS_EXPANDED; t->rowsDirty = true; } int r = RowOf(t, n); if (r >= 0) ScrollTo(w, t, r); }
			return TRUE;
		}
		return FALSE;
	}
	case TVM_ENSUREVISIBLE:
	{
		TNode* n = (TNode*)lp;
		if (!Valid(t, (HTREEITEM)lp)) return FALSE;
		bool changed = false;
		for (TNode* p = n->parent; p; p = p->parent) if (!(p->state & TVIS_EXPANDED)) { Expand(w, t, p, TVE_EXPAND, true); changed = true; }
		(void)changed;
		int r = RowOf(t, n);
		if (r >= 0) EnsureRow(w, t, r);
		return TRUE;
	}
	case TVM_GETITEMRECT:
	{
		HTREEITEM h = *(HTREEITEM*)lp;
		if (!Valid(t, h)) return FALSE;
		Rows(t);
		bool vis;
		RECT rc = ItemRect(w, t, (TNode*)h, wp != 0, &vis);
		if (!vis) return FALSE;
		*(RECT*)lp = rc;
		return TRUE;
	}
	case TVM_GETVISIBLECOUNT: { Geo g = GeoOf(w, t); return g.vis; }
	case TVM_HITTEST:
	{
		TVHITTESTINFO* hi = (TVHITTESTINFO*)lp;
		Geo g = GeoOf(w, t);
		Hit h = HitTestAt(w, t, hi->pt.x, hi->pt.y);
		hi->hItem = (HTREEITEM)h.n;
		if (!h.n)
		{
			hi->flags = hi->pt.y < 0 ? TVHT_ABOVE : hi->pt.y >= g.ch ? TVHT_BELOW : hi->pt.x < 0 ? TVHT_TOLEFT : hi->pt.x >= g.cw ? TVHT_TORIGHT : TVHT_NOWHERE;
			if (hi->pt.y >= 0 && hi->pt.y < g.ch && hi->pt.x >= 0 && hi->pt.x < g.cw) hi->flags = TVHT_NOWHERE;
		}
		else hi->flags = h.part == H_BUTTON ? TVHT_ONITEMBUTTON : h.part == H_STATE ? TVHT_ONITEMSTATEICON : h.part == H_ICON ? TVHT_ONITEMICON : h.part == H_LABEL ? TVHT_ONITEMLABEL : h.part == H_INDENT ? TVHT_ONITEMINDENT : TVHT_ONITEMRIGHT;
		return (LRESULT)hi->hItem;
	}
	case TVM_GETITEM:
	{
		TVITEM* it = (TVITEM*)lp;
		if (!Valid(t, it->hItem)) return FALSE;
		TNode* n = (TNode*)it->hItem;
		if (it->mask & TVIF_TEXT) { std::string s = n->cbText ? TextOf(w, t, n) : n->text; if (it->pszText && it->cchTextMax > 0) { strncpy(it->pszText, s.c_str(), it->cchTextMax - 1); it->pszText[it->cchTextMax - 1] = 0; } }
		if (it->mask & TVIF_IMAGE) it->iImage = n->image;
		if (it->mask & TVIF_SELECTEDIMAGE) it->iSelectedImage = n->selImage;
		if (it->mask & TVIF_CHILDREN) it->cChildren = HasChildren(n) ? 1 : 0;
		if (it->mask & TVIF_PARAM) it->lParam = n->param;
		if (it->mask & TVIF_STATE) { it->state = n->state & it->stateMask; if (n == t->sel) it->state |= (TVIS_SELECTED & it->stateMask); }
		return TRUE;
	}
	case TVM_SETITEM:
	{
		TVITEM* it = (TVITEM*)lp;
		if (!Valid(t, it->hItem)) return FALSE;
		TNode* n = (TNode*)it->hItem;
		if (it->mask & TVIF_TEXT) { if (it->pszText == LPSTR_TEXTCALLBACK) n->cbText = true; else { n->cbText = false; n->text = it->pszText ? it->pszText : ""; } }
		if (it->mask & TVIF_IMAGE) n->image = it->iImage;
		if (it->mask & TVIF_SELECTEDIMAGE) n->selImage = it->iSelectedImage;
		if (it->mask & TVIF_CHILDREN) n->children = it->cChildren;
		if (it->mask & TVIF_PARAM) n->param = it->lParam;
		if (it->mask & TVIF_STATE)
		{
			UINT keepExp = n->state & TVIS_EXPANDED;
			n->state = (n->state & ~it->stateMask) | (it->state & it->stateMask);
			if (!(it->stateMask & TVIS_EXPANDED)) n->state = (n->state & ~TVIS_EXPANDED) | keepExp;
			if ((it->stateMask & TVIS_EXPANDED) && ((n->state & TVIS_EXPANDED) != keepExp)) t->rowsDirty = true;
		}
		Redraw(w);
		return TRUE;
	}
	case TVM_EDITLABEL: if (!Valid(t, (HTREEITEM)lp)) return 0; BeginEdit(w, t, (TNode*)lp); return (LRESULT)t->edit;
	case TVM_ENDEDITLABELNOW: EndEdit(w, t, wp != 0); return TRUE;
	case TVM_GETEDITCONTROL: return (LRESULT)t->edit;
	case TVM_SORTCHILDREN: return TRUE;
	case TVM_CREATEDRAGIMAGE: return 0;
	case WM_NCDESTROY:
	{
		for (size_t i = 0; i < t->roots.size(); i++) FreeNode(t, t->roots[i]);
		delete t->bold;
		delete t; w->ctl = NULL;
		return 0;
	}
	}
	return DefWindowProc(hw, m, wp, lp);
}

// ---------------------------------------------------------------------------------------------------------------------- list view (icons)

struct LItem
{
	std::string text;
	bool cbText, cbImage;
	int image;
	UINT state;
	LPARAM param;
	LItem() : cbText(false), cbImage(false), image(0), state(0), param(0) {}
};

struct LView : Ctl
{
	std::vector<LItem> it;
	PetImageList* il;
	int top;						// the scrolling in pixels
	ScrollPart vs;
	PetWnd* edit; int editIdx;
	int cellW, cellH;
	int lastX, lastY;
	LView() : il(NULL), top(0), vs(true), edit(NULL), editIdx(-1), cellW(75), cellH(75), lastX(0), lastY(0) {}
};

void LCells(PetWnd* w, LView* v, int* perRow, int* totalH)
{
	int cw, ch;
	PetClientSize(w, &cw, &ch);
	int vw = cw;
	int n = (int)v->it.size();
	int pr = std::max(1, vw / v->cellW);
	int rows = (n + pr - 1) / pr;
	if (rows * v->cellH > ch) { vw = cw - 16; pr = std::max(1, vw / v->cellW); rows = (n + pr - 1) / pr; }
	*perRow = pr; *totalH = rows * v->cellH;
}

void LBar(PetWnd* w, LView* v)
{
	int cw, ch, pr, th;
	PetClientSize(w, &cw, &ch);
	LCells(w, v, &pr, &th);
	if (v->top > th - ch) v->top = std::max(0, th - ch);
	v->vs.r.left = cw - 16; v->vs.r.right = cw; v->vs.r.top = 0; v->vs.r.bottom = ch;
	v->vs.min = 0; v->vs.max = th - 1; v->vs.page = ch; v->vs.pos = v->top;
}

std::string LText(PetWnd* w, LView* v, int i)
{
	if (!v->it[i].cbText) return v->it[i].text;
	char buf[260];
	buf[0] = 0;
	NMLVDISPINFO di;
	memset(&di, 0, sizeof(di));
	di.item.mask = LVIF_TEXT; di.item.iItem = i; di.item.pszText = buf; di.item.cchTextMax = 260; di.item.lParam = v->it[i].param;
	PetSendNotify(w, LVN_GETDISPINFO, &di);
	return di.item.pszText ? di.item.pszText : "";
}

RECT LCell(PetWnd* w, LView* v, int i)
{
	int cw, ch, pr, th;
	PetClientSize(w, &cw, &ch);
	LCells(w, v, &pr, &th);
	int x = (i % pr) * v->cellW, y = (i / pr) * v->cellH - v->top;
	RECT r = { x, y, x + v->cellW, y + v->cellH };
	return r;
}

int LHit(PetWnd* w, LView* v, int x, int y)
{
	int cw, ch, pr, th;
	PetClientSize(w, &cw, &ch);
	LCells(w, v, &pr, &th);
	int col = x / v->cellW, row = (y + v->top) / v->cellH;
	if (x < 0 || y < 0 || col >= pr) return -1;
	int i = row * pr + col;
	if (i < 0 || i >= (int)v->it.size()) return -1;
	// only the icon and the label count
	RECT r = LCell(w, v, i);
	int iw = v->il ? v->il->cx : 32, ih = v->il ? v->il->cy : 32;
	int ix = r.left + (v->cellW - iw) / 2, iy = r.top + 4;
	std::string t = LText(w, v, i);
	int tw = std::min(v->cellW - 2, TextW(FontOf(w), t) + 4);
	int tx = r.left + (v->cellW - tw) / 2, ty = iy + ih + 3;
	if ((x >= ix && x < ix + iw && y >= iy && y < iy + ih) || (x >= tx && x < tx + tw && y >= ty && y < ty + TextH(FontOf(w)) + 2)) return i;
	return -1;
}

void LNotifyChanged(PetWnd* w, LView* v, int i, UINT oldS, UINT newS)
{
	NMLISTVIEW nm;
	memset(&nm, 0, sizeof(nm));
	nm.iItem = i; nm.uOldState = oldS; nm.uNewState = newS; nm.uChanged = LVIF_STATE;
	nm.lParam = (i >= 0 && i < (int)v->it.size()) ? v->it[i].param : 0;		// the application reads the item from lParam
	PetSendNotify(w, LVN_ITEMCHANGED, &nm);
}

void LSetSel(PetWnd* w, LView* v, int i)
{
	// single selection: the focus and the selection
	for (int k = 0; k < (int)v->it.size(); k++)
	{
		UINT o = v->it[k].state;
		UINT n = (k == i) ? (LVIS_SELECTED | LVIS_FOCUSED) : (o & ~(LVIS_SELECTED | LVIS_FOCUSED));
		if (n != o) { v->it[k].state = n; LNotifyChanged(w, v, k, o, n); }
	}
	if (i >= 0)
	{
		RECT r = LCell(w, v, i);
		int cw, ch;
		PetClientSize(w, &cw, &ch);
		if (r.top < 0) v->top += r.top; else if (r.bottom > ch) v->top += r.bottom - ch;
		LBar(w, v);
	}
	PetInvalidate(w, NULL, true);
}

int LSel(LView* v) { for (size_t i = 0; i < v->it.size(); i++) if (v->it[i].state & LVIS_FOCUSED) return (int)i; return -1; }

void LEndEdit(PetWnd* w, LView* v, bool cancel)
{
	if (!v->edit) return;
	PetWnd* e = v->edit;
	int idx = v->editIdx;
	v->edit = NULL; v->editIdx = -1;
	char buf[260];
	buf[0] = 0;
	if (!cancel) SendMessage((HWND)e, WM_GETTEXT, 259, (LPARAM)buf);
	NMLVDISPINFO di;
	memset(&di, 0, sizeof(di));
	di.item.mask = LVIF_TEXT; di.item.iItem = idx; di.item.pszText = cancel ? NULL : buf; di.item.cchTextMax = 260;
	if (idx >= 0 && idx < (int)v->it.size()) di.item.lParam = v->it[idx].param;
	DestroyWindow((HWND)e);
	if (PetWndValid(w)) SetFocus((HWND)w);
	LRESULT r = 0;
	if (w->parent) { di.hdr.hwndFrom = (HWND)w; di.hdr.idFrom = w->id; di.hdr.code = LVN_ENDLABELEDIT; r = SendMessage((HWND)w->parent, WM_NOTIFY, (WPARAM)w->id, (LPARAM)&di); }
	if (r && !cancel && idx >= 0 && idx < (int)v->it.size() && !v->it[idx].cbText) v->it[idx].text = buf;
	PetInvalidate(w, NULL, true);
}

LRESULT CALLBACK ListViewProc(HWND hw, UINT m, WPARAM wp, LPARAM lp)
{
	PetWnd* w = W(hw);
	LView* v = State<LView>(w);
	if (!v && m != WM_NCCREATE) return DefWindowProc(hw, m, wp, lp);
	int cw = 0, ch = 0;
	if (v) PetClientSize(w, &cw, &ch);
	switch (m)
	{
	case WM_NCCREATE: w->ctl = new LView(); return 1;
	case WM_ERASEBKGND: return 1;
	case WM_ENABLE: PetInvalidate(w, NULL, true); return 0;
	case WM_SETFOCUS: PetInvalidate(w, NULL, true); { NMHDR nm; memset(&nm, 0, sizeof(nm)); PetSendNotify(w, NM_SETFOCUS, &nm); } return 0;
	case WM_KILLFOCUS: PetInvalidate(w, NULL, true); return 0;
	case WM_SIZE: LBar(w, v); return 0;
	case WM_GETDLGCODE: return DLGC_WANTARROWS | DLGC_WANTCHARS;
	case WM_USER + 0x201: if (v->edit) LEndEdit(w, v, wp != 0 || lp == 2); return 0;
	case WM_PAINT:
	{
		PAINTSTRUCT ps;
		HDC h = BeginPaint(hw, &ps);
		PetDC* dc = (PetDC*)h;
		LBar(w, v);
		int pr, th;
		LCells(w, v, &pr, &th);
		RECT all = { 0, 0, cw, ch };
		Rect(dc, all, PetSysColor(5));
		PetFont* f = FontOf(w);
		bool focus = PetFocus == w;
		int lh = TextH(f);
		for (int i = 0; i < (int)v->it.size(); i++)
		{
			RECT r = LCell(w, v, i);
			if (r.bottom < 0 || r.top > ch) continue;
			int iw = v->il ? v->il->cx : 32, ih = v->il ? v->il->cy : 32;
			int ix = r.left + (v->cellW - iw) / 2, iy = r.top + 4;
			bool sel = (v->it[i].state & LVIS_SELECTED) != 0;
			int img = v->it[i].image;
			if (v->it[i].cbImage)
			{
				NMLVDISPINFO di;
				memset(&di, 0, sizeof(di));
				di.item.mask = LVIF_IMAGE; di.item.iItem = i; di.item.lParam = v->it[i].param; di.item.iImage = 0;
				PetSendNotify(w, LVN_GETDISPINFO, &di);
				img = di.item.iImage;
			}
			DrawImage(dc, v->il, img, ix, iy, false);
			if (sel && v->il)
			{
				// the selected icon is dimmed with the highlight color
				COLORREF hc = PetSysColor(13);
				if (v->il && img >= 0 && img < (int)v->il->img.size())
				{
					PetBitmap* b = v->il->img[img];
					for (int yy = 0; yy < b->h; yy++)
						for (int xx = 0; xx < b->w; xx++)
							if (((xx + yy) & 1) && (b->px[(size_t)yy * b->w + xx] >> 24)) PetFill(dc, ix + xx, iy + yy, 1, 1, hc);
				}
			}
			// the label: up to two lines
			std::string t = (v->edit && v->editIdx == i) ? "" : LText(w, v, i);
			int maxw = v->cellW - 4;
			std::vector<std::string> lines;
			std::string cur;
			for (size_t k = 0; k < t.size(); k++)
			{
				if (TextW(f, cur + t[k]) > maxw)
				{
					if (lines.size() == 1) { while (!cur.empty() && TextW(f, cur + "...") > maxw) cur.erase(cur.size() - 1); cur += "..."; break; }
					lines.push_back(cur); cur.clear();
				}
				cur += t[k];
			}
			if (!cur.empty() || lines.empty()) lines.push_back(cur);
			int ty = iy + ih + 3;
			for (size_t k = 0; k < lines.size() && k < 2; k++)
			{
				int tw = TextW(f, lines[k]);
				int tx = r.left + (v->cellW - tw) / 2;
				RECT tr = { tx - 2, ty, tx + tw + 2, ty + lh + 1 };
				COLORREF fg = PetSysColor(8);
				if (sel)
				{
					if (PetSkinOn())
					{
						if (focus) { PetRoundFill(dc, tr.left - 1, tr.top, tr.right - tr.left + 2, tr.bottom - tr.top, 6, PetSkinColor(SK_SECCONT)); fg = PetSkinColor(SK_ONSECCONT); }
						else if (w->style & LVS_SHOWSELALWAYS) PetRoundFill(dc, tr.left - 1, tr.top, tr.right - tr.left + 2, tr.bottom - tr.top, 6, PetSkinColor(SK_HIGH));
					}
					else
					if (focus) { Rect(dc, tr, PetSysColor(13)); fg = PetSysColor(14); }
					else if (w->style & LVS_SHOWSELALWAYS) Rect(dc, tr, PetSysColor(15));
				}
				DrawStr(dc, f, tx, ty + 1, lines[k], fg);
				if ((v->it[i].state & LVIS_FOCUSED) && focus && k == 0 && !PetSkinOn()) Dotted(dc, tr);
				ty += lh + 1;
			}
		}
		if (th > ch) { v->vs.enabled = w->enabled; v->vs.Draw(dc); }
		EndPaint(hw, &ps);
		return 0;
	}
	case WM_MOUSEWHEEL: v->top = std::max(0, v->top + ((short)HIWORD(wp) > 0 ? -v->cellH / 2 : v->cellH / 2)); LBar(w, v); PetInvalidate(w, NULL, true); return 0;
	case WM_TIMER:
		if (wp == PETTM_REPEAT && v->vs.part)
		{
			int code;
			SetTimer(hw, PETTM_REPEAT, 60, NULL);
			if (v->vs.Repeat(v->lastX, v->lastY, &code)) { v->top = v->vs.pos; PetInvalidate(w, NULL, false); }
		}
		return 0;
	case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: case WM_RBUTTONDOWN:
	{
		int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
		v->lastX = x; v->lastY = y;
		SetFocus(hw);
		if (v->edit) LEndEdit(w, v, false);
		int pr, th;
		LCells(w, v, &pr, &th);
		LBar(w, v);
		if (m == WM_LBUTTONDOWN && th > ch && In(v->vs.r, x, y))
		{
			int code;
			SetCapture(hw);
			if (v->vs.Down(x, y, &code)) { v->top = v->vs.pos; PetInvalidate(w, NULL, false); }
			if (v->vs.part && v->vs.part != 3) SetTimer(hw, PETTM_REPEAT, 400, NULL);
			return 0;
		}
		int i = LHit(w, v, x, y);
		NMHDR nm; memset(&nm, 0, sizeof(nm));
		if (m == WM_LBUTTONDBLCLK) PetSendNotify(w, NM_DBLCLK, &nm); else if (m == WM_LBUTTONDOWN) PetSendNotify(w, NM_CLICK, &nm);
		if (i >= 0) LSetSel(w, v, i);
		else if (!(w->style & LVS_SINGLESEL)) {}
		return 0;
	}
	case WM_MOUSEMOVE:
	{
		int x = (short)LOWORD(lp), y = (short)HIWORD(lp);
		v->lastX = x; v->lastY = y;
		if (v->vs.part == 3) { int code; if (v->vs.Move(x, y, &code)) { v->top = v->vs.pos; PetInvalidate(w, NULL, false); } }
		return 0;
	}
	case WM_LBUTTONUP: if (v->vs.part) { v->vs.Up(); KillTimer(hw, PETTM_REPEAT); ReleaseCapture(); PetInvalidate(w, NULL, false); } return 0;
	case WM_CAPTURECHANGED: v->vs.Up(); KillTimer(hw, PETTM_REPEAT); return 0;
	case WM_KEYDOWN:
	{
		if (v->edit) return 0;
		int n = (int)v->it.size();
		int cur = LSel(v);
		int pr, th;
		LCells(w, v, &pr, &th);
		if (wp == VK_RETURN) { NMHDR nm; memset(&nm, 0, sizeof(nm)); PetSendNotify(w, NM_RETURN, &nm); return 0; }
		if (wp == VK_F2 && (w->style & LVS_EDITLABELS) && cur >= 0) { PostMessage(hw, LVM_EDITLABEL, cur, 0); return 0; }
		int t = cur;
		switch (wp)
		{
		case VK_LEFT: t = cur - 1; break;
		case VK_RIGHT: t = cur + 1; break;
		case VK_UP: t = cur - pr; break;
		case VK_DOWN: t = cur + pr; break;
		case VK_HOME: t = 0; break;
		case VK_END: t = n - 1; break;
		case VK_PRIOR: t = cur - pr * std::max(1, ch / v->cellH - 1); break;
		case VK_NEXT: t = cur + pr * std::max(1, ch / v->cellH - 1); break;
		default: return 0;
		}
		if (cur < 0) t = 0;
		t = std::max(0, std::min(n - 1, t));
		if (n > 0 && t != cur) LSetSel(w, v, t);
		return 0;
	}
	case WM_CHAR:
		if (wp >= 32 && !v->edit)
		{
			int n = (int)v->it.size(), cur = LSel(v);
			for (int k = 1; k <= n; k++)
			{
				int i = (cur + k) % n;
				std::string t = LText(w, v, i);
				if (!t.empty() && toupper((unsigned char)t[0]) == toupper((int)wp)) { LSetSel(w, v, i); break; }
			}
		}
		return 0;
	case LVM_SETIMAGELIST: { PetImageList* o = v->il; v->il = (PetImageList*)lp; PetInvalidate(w, NULL, true); return (LRESULT)o; }
	case LVM_GETIMAGELIST: return (LRESULT)v->il;
	case LVM_DELETEALLITEMS: LEndEdit(w, v, true); v->it.clear(); v->top = 0; PetInvalidate(w, NULL, true); return TRUE;
	case LVM_GETITEMCOUNT: return (LRESULT)v->it.size();
	case LVM_INSERTITEM:
	{
		const LVITEM* li = (const LVITEM*)lp;
		LItem n;
		if (li->mask & LVIF_TEXT) { if (li->pszText == LPSTR_TEXTCALLBACK) n.cbText = true; else n.text = li->pszText ? li->pszText : ""; }
		if (li->mask & LVIF_IMAGE) { n.image = li->iImage; if (li->iImage == I_IMAGECALLBACK) n.cbImage = true; }
		if (li->mask & LVIF_PARAM) n.param = li->lParam;
		if (li->mask & LVIF_STATE) n.state = li->state & li->stateMask;
		int pos = li->iItem;
		if (pos < 0 || pos > (int)v->it.size()) pos = (int)v->it.size();
		v->it.insert(v->it.begin() + pos, n);
		LBar(w, v);
		PetInvalidate(w, NULL, true);
		return pos;
	}
	case LVM_SETITEM:
	{
		const LVITEM* li = (const LVITEM*)lp;
		if (li->iItem < 0 || li->iItem >= (int)v->it.size()) return FALSE;
		LItem& n = v->it[li->iItem];
		if (li->mask & LVIF_TEXT) { if (li->pszText == LPSTR_TEXTCALLBACK) n.cbText = true; else { n.cbText = false; n.text = li->pszText ? li->pszText : ""; } }
		if (li->mask & LVIF_IMAGE) { n.image = li->iImage; n.cbImage = li->iImage == I_IMAGECALLBACK; }
		if (li->mask & LVIF_PARAM) n.param = li->lParam;
		PetInvalidate(w, NULL, true);
		return TRUE;
	}
	case LVM_GETITEM:
	{
		LVITEM* li = (LVITEM*)lp;
		if (li->iItem < 0 || li->iItem >= (int)v->it.size()) return FALSE;
		LItem& n = v->it[li->iItem];
		if ((li->mask & LVIF_TEXT) && li->pszText && li->cchTextMax > 0) { std::string s = LText(w, v, li->iItem); strncpy(li->pszText, s.c_str(), li->cchTextMax - 1); li->pszText[li->cchTextMax - 1] = 0; }
		if (li->mask & LVIF_IMAGE) li->iImage = n.image;
		if (li->mask & LVIF_PARAM) li->lParam = n.param;
		if (li->mask & LVIF_STATE) li->state = n.state & li->stateMask;
		return TRUE;
	}
	case LVM_SETITEMSTATE:
	{
		const LVITEM* li = (const LVITEM*)lp;
		int i = (int)wp;
		if (i < 0) return FALSE;
		if (i >= (int)v->it.size()) return FALSE;
		if ((li->stateMask & (LVIS_SELECTED | LVIS_FOCUSED)) && (li->state & (LVIS_SELECTED | LVIS_FOCUSED))) LSetSel(w, v, i);
		else if (li->stateMask & (LVIS_SELECTED | LVIS_FOCUSED))
		{
			UINT o = v->it[i].state, nw = o & ~(li->stateMask & (LVIS_SELECTED | LVIS_FOCUSED));
			if (nw != o) { v->it[i].state = nw; LNotifyChanged(w, v, i, o, nw); PetInvalidate(w, NULL, true); }
		}
		return TRUE;
	}
	case LVM_GETITEMSTATE: return ((int)wp >= 0 && (int)wp < (int)v->it.size()) ? (v->it[wp].state & lp) : 0;
	case LVM_GETSELECTEDCOUNT: { int c = 0; for (size_t i = 0; i < v->it.size(); i++) if (v->it[i].state & LVIS_SELECTED) c++; return c; }
	case LVM_GETNEXTITEM:
	{
		int from = (int)wp, n = (int)v->it.size();
		for (int i = from + 1; i < n; i++)
		{
			if ((lp & LVNI_SELECTED) && !(v->it[i].state & LVIS_SELECTED)) continue;
			if ((lp & LVNI_FOCUSED) && !(v->it[i].state & LVIS_FOCUSED)) continue;
			return i;
		}
		return -1;
	}
	case LVM_ARRANGE: LBar(w, v); PetInvalidate(w, NULL, true); return TRUE;
	case LVM_ENSUREVISIBLE:
	{
		if ((int)wp < 0 || (int)wp >= (int)v->it.size()) return FALSE;
		RECT r = LCell(w, v, (int)wp);
		if (r.top < 0) v->top += r.top; else if (r.bottom > ch) v->top += r.bottom - ch;
		LBar(w, v); PetInvalidate(w, NULL, true);
		return TRUE;
	}
	case LVM_GETITEMRECT:
	{
		RECT* r = (RECT*)lp;
		if ((int)wp < 0 || (int)wp >= (int)v->it.size()) return FALSE;
		*r = LCell(w, v, (int)wp);
		return TRUE;
	}
	case LVM_HITTEST: { LVHITTESTINFO* hi = (LVHITTESTINFO*)lp; hi->iItem = LHit(w, v, hi->pt.x, hi->pt.y); hi->flags = hi->iItem >= 0 ? LVHT_ONITEM : LVHT_NOWHERE; return hi->iItem; }
	case LVM_SORTITEMS:
	{
		PFNLVCOMPARE cmp = (PFNLVCOMPARE)lp;
		LPARAM user = (LPARAM)wp;
		int sel = LSel(v);
		LPARAM selParam = sel >= 0 ? v->it[sel].param : 0;
		std::stable_sort(v->it.begin(), v->it.end(), [&](const LItem& a, const LItem& b) { return cmp(a.param, b.param, user) < 0; });
		(void)selParam;
		PetInvalidate(w, NULL, true);
		return TRUE;
	}
	case LVM_EDITLABEL:
	{
		int i = (int)wp;
		if (i < 0 || i >= (int)v->it.size()) return 0;
		LEndEdit(w, v, true);
		NMLVDISPINFO di;
		memset(&di, 0, sizeof(di));
		di.item.mask = LVIF_TEXT | LVIF_PARAM; di.item.iItem = i; di.item.lParam = v->it[i].param;
		std::string txt = LText(w, v, i);
		di.item.pszText = (char*)txt.c_str();
		di.hdr.hwndFrom = hw; di.hdr.idFrom = w->id; di.hdr.code = LVN_BEGINLABELEDIT;
		RECT r = LCell(w, v, i);
		int ih = v->il ? v->il->cy : 32;
		int ty = r.top + 4 + ih + 3;
		RECT rc = { r.left + 1, ty, r.right - 1, ty + TextH(FontOf(w)) + 4 };
		// as in Windows the edit control exists when the owner is told (LVM_GETEDITCONTROL); the owner can refuse
		v->edit = MakeLabelEdit(w, txt, rc);
		v->editIdx = i;
		if (w->parent && SendMessage((HWND)w->parent, WM_NOTIFY, (WPARAM)w->id, (LPARAM)&di))
		{
			PetWnd* e = v->edit;
			v->edit = NULL; v->editIdx = -1;
			if (e) DestroyWindow((HWND)e);
			SetFocus(hw);
			return 0;
		}
		return (LRESULT)v->edit;
	}
	case LVM_GETEDITCONTROL: return (LRESULT)v->edit;
	case WM_NCDESTROY: delete v; w->ctl = NULL; return 0;
	}
	return DefWindowProc(hw, m, wp, lp);
}
}	// anonymous

void PetRegisterViews()
{
	PetAddClass("SysTreeView32", TreeProc, CS_DBLCLKS, NULL);
	PetAddClass("SysListView32", ListViewProc, CS_DBLCLKS, NULL);
}
