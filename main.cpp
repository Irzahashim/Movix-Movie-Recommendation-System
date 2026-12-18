// ===========================================================================
//  main.cpp  --  FRONT END (SHARED FILE)  --  run the program from this file
// ===========================================================================
//  The Windows screen of Movix: a pastel "browser window" drawn by hand with GDI.
//  There is no viva on this file. It only calls the backend:
//     Engine.h  (Engine class)  +  Member1.h ... Member4.h (data structures)
//
//  Which screen uses which member's structure:
//     Search box, suggestions, A-Z page, Developer tab traversals ... Member 2 (BST, Queue)
//     Watch next list ................................................ Member 2 (Queue)
//     Genre / actor lists, BST vs AVL test ........................... Member 1 (AVL, Linked list)
//     Home lists (Trending, Top rated), Related movies, Top pick ..... Member 3 (Max-heap)
//     Browse page ..................................................... Member 3 (General tree)
//     Back / Forward, Recent, Reviews ................................. Member 4 (Stack, Review list)
//     "Help me choose" page ........................................... Member 4 (Decision tree)
//
//  Build (Code::Blocks / g++):  g++ -std=c++17 -O2 main.cpp -o Movix.exe -mwindows -lgdi32 -static
//  Keep Engine.h, Member1.h ... Member4.h and movies.txt in the same folder.
// ===========================================================================
#include <cmath>
#include <ctime>
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#ifdef _MSC_VER
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "user32.lib")
#endif
#include "Engine.h"

// ===== Windows UI: pastel "browser window", drawn by hand with GDI, scaled to fit small screens =====
static const int WIN_W = 1000, WIN_H = 700;             // design size
static const COLORREF C_BACKDROP = RGB(201, 226, 242), C_INK = RGB(61, 61, 92), C_WHITE = RGB(255, 255, 255);
static const COLORREF C_TOOLBAR = RGB(236, 232, 248), C_OFF = RGB(240, 238, 246), C_MUTED = RGB(125, 125, 155);
static const COLORREF C_SKY = RGB(168, 220, 241), C_PINK = RGB(250, 200, 214), C_MINT = RGB(190, 235, 212);
static const COLORREF C_BUTTER = RGB(255, 240, 176), C_LAV = RGB(218, 205, 243), C_PEACH = RGB(255, 214, 186);
static const COLORREF C_GOLD = RGB(255, 207, 100);
static const COLORREF PALETTE[6] = { C_SKY, C_PINK, C_MINT, C_BUTTER, C_LAV, C_PEACH };
static const COLORREF C_LOGO = C_SKY;                   // the big "Movix" title is ONE colour (change here)
static const int ID_EDIT = 1001;
static const char* LEGEND = "Search: BST  |  Genre and cast: AVL  |  Trending: heap  |  Back and Forward: 2 stacks  |  "
"Watch next: queue  |  Genre lists: linked list";
enum Action {
    A_NONE, A_SEARCH, A_TOP_PICK, A_CLEAR, A_OPEN, A_BACK, A_FORWARD, A_HOME, A_ADD_WATCH, A_REMOVE, A_MARK_WATCHED,
    A_GENRE_PREV, A_GENRE_NEXT, A_RUN_TEST, A_TRAVERSE, A_TAB_MAIN, A_TAB_DEV, A_CAST, A_ADD_PAGE, A_EDIT, A_SAVE,
    A_AZ_PAGE, A_LETTER, A_REVIEWS, A_STAR, A_POST, A_CHOOSE, A_YES, A_NO, A_UNDO, A_TREE_PAGE, A_NODE, A_MIN, A_MAX, A_CLOSE
};
struct Hit { RECT r; int action, arg; };
static Engine engine;
static HINSTANCE hInstance;
static HWND hMain, hEdit, hForm[9], hReview;                     // hForm = the 9 text boxes of the add-movie page
static WNDPROC oldEditProc;
static HBRUSH brushField;
static HFONT fHero, fBody, fBold, fHead, fChip, fChipB, fT2, fMono, fEdit, fEditS;
static double gScale = 1.0;
static int offX, offY;                                  // page is scaled uniformly and centred (window can be maximised)
static int currentId = -1;                              // movie on screen
enum Page { P_HOME, P_MOVIE, P_DEV, P_ADD, P_AZ, P_REVIEW, P_CHOOSE, P_TREE };
static int page = P_HOME, backPage = P_HOME;            // page on screen (backPage = where the developer tab returns to)
static List<int> suggIds, trendIds, recentIds, genreIds, watchIds;
static bool suggShown, settingText;
static int suggSel = -1, genreIdx, currentRank, currentWatchPos;
static string status;
static List<string> genres, compareLines;
static List<Rec> recs;
static string castPick;                                 // actor clicked on the movie page ...
static List<int> castIds;                             // ... and his/her other movies
static int editId = -1, pendingStars;                   // movie being edited (-1 = adding a new one) / stars picked on the review page
static char azLetter; static List<int> azIds;         // A-Z page: chosen letter and the movies that start with it
static DecisionTree dtree;                              // "Help me choose": the decision tree + the stack of answers (Member4.h)
static GeneralTree htree; static List<GNode*> hRows;    // Browse hierarchy (Member3.h) + the nodes drawn on screen (row index -> node)
static string travText;                                 // developer tab: result of the last tree traversal
static List<Hit> hits;                                // rebuilt on every paint
static bool hasHover, tracking;
static RECT hoverRect;
static RECT R(int l, int t, int r, int b) { RECT x = { l, t, r, b }; return x; }
static int sc(int v) { return (int)(v * gScale + 0.5); }
static HFONT makeFont(int px, bool bold, const char* face) {
    return CreateFontA(-px, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
}
static string shorten(const string& s, size_t n) { return s.size() <= n ? s : s.substr(0, n - 3) + "..."; }
static string ratingText(double r) { char b[16]; snprintf(b, sizeof b, "%.1f", r); return b; }
static COLORREF mix(COLORREF a, COLORREF b, int pct) {  // pct % of b
    return RGB(GetRValue(a) * (100 - pct) / 100 + GetRValue(b) * pct / 100, GetGValue(a) * (100 - pct) / 100 + GetGValue(b) * pct / 100,
        GetBValue(a) * (100 - pct) / 100 + GetBValue(b) * pct / 100);
}
static COLORREF genreColor(const string& g) {           // same genre = same colour
    unsigned h = 0;
    for (char c : g) h = h * 31 + (unsigned char)c;
    return PALETTE[h % 6];
}

// ---- search bar: big on the home page, compact in the toolbar on the other pages ----
static bool compactBar() { return page != P_HOME; }
static RECT pillRect() { return compactBar() ? R(150, 60, 790, 88) : R(250, 240, 750, 284); }
static void layoutEdit() {                              // put the real edit box inside the pill
    bool c = compactBar(); RECT p = pillRect();
    int l = p.left + (c ? 38 : 46), r = p.right - (c ? 40 : 52), h = c ? 22 : 28, t = (p.top + p.bottom) / 2 - h / 2;
    SendMessageA(hEdit, WM_SETFONT, (WPARAM)(c ? fEditS : fEdit), TRUE);
    MoveWindow(hEdit, offX + sc(l), offY + sc(t), sc(r - l), sc(h), TRUE);
    for (int i = 0; i < 9; ++i) {                       // add-movie text boxes: only visible on that page
        SendMessageA(hForm[i], WM_SETFONT, (WPARAM)fEditS, TRUE);
        MoveWindow(hForm[i], offX + sc(216), offY + sc(144 + i * 44), sc(690), sc(i == 8 ? 52 : 24), TRUE);
        ShowWindow(hForm[i], page == P_ADD ? SW_SHOW : SW_HIDE);
    }
    SendMessageA(hReview, WM_SETFONT, (WPARAM)fEditS, TRUE);    // review text box (inside the frame drawn on the review page)
    MoveWindow(hReview, offX + sc(66), offY + sc(216), sc(620), sc(24), TRUE);
    ShowWindow(hReview, page == P_REVIEW ? SW_SHOW : SW_HIDE);
}
static void redraw() { InvalidateRect(hMain, NULL, FALSE); }
static string getSearchText() { char b[512]; GetWindowTextA(hEdit, b, sizeof b); return trim(b); }
static void setSearchText(const string& s) {
    settingText = true;                                 // SetWindowText also sends EN_CHANGE
    SetWindowTextA(hEdit, s.c_str()); settingText = false;
}
static void hideSuggestions() { suggShown = false; suggSel = -1; }
static void refreshData() {
    trendIds = engine.trending(5); recentIds = engine.recent(4);
    genreIds = engine.topRated(5, genres[genreIdx]); watchIds = engine.watchNext.items();
    recs = currentId >= 0 ? engine.recommend(currentId, 6) : List<Rec>(); currentRank = 1;
    currentWatchPos = 0; castIds.clear();
    if (!castPick.empty()) for (int id : engine.moviesOf(castPick)) if (id != currentId && castIds.size() < 4) castIds.push_back(id);
    if (currentId < 0) return;
    for (const Movie& m : engine.movies) if (m.rating > engine.movies[currentId].rating) ++currentRank;
    for (size_t i = 0; i < watchIds.size(); ++i) if (watchIds[i] == currentId) currentWatchPos = (int)i + 1;
}

// Switch page: movie id >= 0 shows that movie, -1 goes home.
static void goTo(int id) {
    currentId = id < 0 ? currentId : id; page = id >= 0 ? P_MOVIE : P_HOME; castPick.clear();
    setSearchText(id >= 0 ? engine.movies[id].title : ""); hideSuggestions(); status.clear(); layoutEdit();
    refreshData(); redraw();
}
static void openMovie(int id) { engine.open(id); goTo(id); }
static void doSearch() {
    string text = getSearchText();
    if (text.empty()) { status = "Type a movie title to search."; redraw(); return; }
    int id = engine.find(text);
    if (id < 0 && !engine.suggest(text, 1).empty()) id = engine.suggest(text, 1)[0];
    if (id >= 0) { openMovie(id); return; }
    suggIds = engine.didYouMean(text, 3); suggShown = !suggIds.empty(); suggSel = -1;
    status = "No movie called \"" + shorten(text, 40) + "\"." + (suggShown ? " Did you mean:" : " Check the spelling or type fewer letters.");
    redraw();
}
static void saveMovie() {                               // check the 9 boxes, add the movie and append a line to movies.txt
    string f[9];                                        // 0 title, 1 year, 2 rating, 3 genres, 4 director, 5 writer, 6 cast, 7 where, 8 description
    for (int i = 0; i < 9; ++i) {
        char b[800]; GetWindowTextA(hForm[i], b, sizeof b); f[i] = trim(b);
        replace_if(f[i].begin(), f[i].end(), [](char c) { return c == '|' || c == '\r' || c == '\n'; }, ' ');
    }
    if (editId >= 0) {                                  // edit mode: only director, writer, cast, where, description are saved
        int id = editId; editId = -1; engine.setInfo(id, f[4], f[5], f[6], f[7], f[8]); engine.saveAll();
        goTo(id); status = "Saved the new info of \"" + engine.movies[id].title + "\" to movies.txt."; redraw(); return;
    }
    int old = engine.find(f[0]);
    if (old >= 0) {                                     // title already exists: only fill in the boxes that were typed
        const Movie& m = engine.movies[old];
        engine.setInfo(old, f[4].empty() ? m.director : f[4], f[5].empty() ? m.writer : f[5], f[6].empty() ? join(m.cast, ";") : f[6],
                       f[7].empty() ? m.where : f[7], f[8].empty() ? m.desc : f[8]);
        engine.saveAll(); goTo(old); status = "\"" + engine.movies[old].title + "\" already existed, so its info was updated."; redraw(); return;
    }
    if (f[0].empty() || f[3].empty() || atoi(f[1].c_str()) < 1888 || atof(f[2].c_str()) <= 0 || atof(f[2].c_str()) > 10) {
        status = "Please fill in the title, year (e.g. 2014), rating (0-10) and at least one genre."; redraw(); return;
    }
    string row = f[0] + "|" + f[1] + "|" + f[3] + "|" + f[2] + "|5|" + f[4] + "|" + f[5] + "|" + f[6] + "|" + f[7] + "|" + f[8];
    int id = engine.addLine(row); engine.saveAll(); genres = engine.genreNames();
    for (HWND e : hForm) SetWindowTextA(e, "");
    openMovie(id); status = "Added \"" + f[0] + "\" and saved it to movies.txt."; redraw();
}
static void postReview() {                              // stars + text from the review page -> this movie's linked list
    char b[400]; GetWindowTextA(hReview, b, sizeof b); string t = trim(b);
    replace_if(t.begin(), t.end(), [](char c) { return c == '|' || c == '\r' || c == '\n'; }, ' ');
    if (pendingStars == 0) { status = "Pick 1 to 5 stars first."; redraw(); return; }
    engine.addReview(currentId, pendingStars, t); pendingStars = 0; SetWindowTextA(hReview, "");
    status = "Thanks! Your review was added (saved in reviews.txt)."; redraw();
}
static void onAction(int action, int arg) {
    string title = currentId >= 0 ? engine.movies[currentId].title : "";
    switch (action) {
    case A_SEARCH: doSearch(); break;
    case A_TOP_PICK: openMovie(engine.topPick()); break;
    case A_HOME: goTo(-1); break;
    case A_TAB_MAIN: case A_TAB_DEV:
        if (action == A_TAB_DEV) { if (page != P_DEV) backPage = page; page = P_DEV; } else if (page == P_DEV) page = backPage;
        hideSuggestions(); layoutEdit(); redraw();
        break;
    case A_CLEAR: setSearchText(""); hideSuggestions(); status.clear(); redraw(); break;
    case A_OPEN: openMovie(arg); break;
    case A_BACK: { int id = engine.goBack(); if (id >= 0) goTo(id); break; }
    case A_ADD_WATCH:
        if (currentId < 0) break;
        status = engine.watchAdd(currentId) ? "Added \"" + title + "\" to Watch next." : "\"" + title + "\" is already in Watch next.";
        refreshData(); redraw();
        break;
    case A_MARK_WATCHED: {
        int id = engine.watchDone();
        status = id < 0 ? "Watch next is empty. Add a movie first." : "Marked \"" + engine.movies[id].title + "\" as watched.";
        refreshData(); redraw();
        break;
    }
    case A_GENRE_PREV: case A_GENRE_NEXT:
        genreIdx = (genreIdx + (action == A_GENRE_NEXT ? 1 : (int)genres.size() - 1)) % (int)genres.size();
        refreshData(); redraw();
        break;
    case A_RUN_TEST: compareLines = engine.compareTrees(); redraw(); break;
    case A_CAST: castPick = engine.movies[currentId].cast[arg]; status.clear(); refreshData(); redraw(); break;
    case A_ADD_PAGE:
        editId = -1; for (HWND e : hForm) { SetWindowTextA(e, ""); SendMessageA(e, EM_SETREADONLY, FALSE, 0); }
        page = P_ADD; hideSuggestions(); status.clear(); layoutEdit(); redraw(); SetFocus(hForm[0]); return;
    case A_EDIT: {                                      // add-movie form filled with this movie; only director ... description can change
        const Movie& m = engine.movies[currentId]; editId = currentId;
        string v[9] = { m.title, to_string(m.year), ratingText(m.rating), join(m.genres, ";"), m.director, m.writer, join(m.cast, ";"), m.where, m.desc };
        for (int i = 0; i < 9; ++i) { SetWindowTextA(hForm[i], v[i].c_str()); SendMessageA(hForm[i], EM_SETREADONLY, i < 4, 0); }
        page = P_ADD; hideSuggestions(); status.clear(); layoutEdit(); redraw(); SetFocus(hForm[4]); return;
    }
    case A_FORWARD: { int id = engine.goForward(); if (id >= 0) goTo(id); break; }
    case A_REMOVE:                                      // delete any movie from the middle of the Watch next queue
        engine.watchNext.remove(arg); status = "Removed \"" + engine.movies[arg].title + "\" from Watch next."; refreshData(); redraw();
        break;
    case A_AZ_PAGE: page = P_AZ; hideSuggestions(); layoutEdit(); redraw(); break;
    case A_LETTER: azLetter = (char)('a' + arg); azIds = engine.suggest(string(1, azLetter), 200); redraw(); break;
    case A_REVIEWS:
        if (arg == 0) { goTo(currentId); break; }
        page = P_REVIEW; pendingStars = 0; status.clear(); SetWindowTextA(hReview, ""); layoutEdit(); redraw(); SetFocus(hReview); return;
    case A_STAR: pendingStars = arg; redraw(); break;
    case A_POST: postReview(); break;
    case A_CHOOSE: page = P_CHOOSE; dtree.restart(); hideSuggestions(); layoutEdit(); redraw(); break;
    case A_YES: case A_NO: dtree.answer(action == A_YES); redraw(); break;     // go down the Yes branch or the No branch
    case A_UNDO: dtree.undo(); redraw(); break;                                // go back up one question
    case A_TREE_PAGE: page = P_TREE; hideSuggestions(); layoutEdit(); redraw(); break;
    case A_NODE: {                                      // movie: open it. Other nodes: open / close (the siblings close)
        GNode* n = hRows[arg];
        if (n->movieId >= 0) { openMovie(n->movieId); break; }
        if (!n->open) {
            for (GNode* sib : n->parent->kids) sib->open = false;
            if (n->parent != htree.root) {                   // a genre: its kids are its 5 best movies
                htree.clearKids(n);
                for (int id : engine.topRated(5, n->name)) htree.addKid(n, engine.movies[id].title, id);
            }
            n->open = true;
        } else n->open = false;
        redraw(); break;
    }
    case A_TRAVERSE: {                                  // first 8 titles of the chosen traversal of the title BST
        auto& T = engine.titleIndex;
        List<BSTNode*> v = arg == 0 ? T.preorder() : arg == 1 ? T.inorder() : arg == 2 ? T.postorder() : T.levelorder();
        static const char* NAME[4] = { "Preorder (root, left, right)", "Inorder (left, root, right) = A to Z", "Postorder (left, right, root)", "Level order (queue)" };
        travText = string(NAME[arg]) + ":  ";
        for (size_t i = 0; i < v.size() && i < 8; ++i) travText += (i ? ", " : "") + v[i]->key;
        travText += ", ..."; redraw(); break;
    }
    case A_SAVE: saveMovie(); break;
    case A_MIN: ShowWindow(hMain, SW_MINIMIZE); break;
    case A_MAX: ShowWindow(hMain, IsZoomed(hMain) ? SW_RESTORE : SW_MAXIMIZE); break;
    case A_CLOSE: PostMessageA(hMain, WM_CLOSE, 0, 0); return;
    }
    SetFocus(hEdit);
}
static bool hot(const RECT& r) { return hasHover && EqualRect(&r, &hoverRect); }
static void addHit(const RECT& r, int action, int arg = 0) { hits.push_back({ r, action, arg }); }
static void rrect(HDC dc, const RECT& r, int radius, int fill, COLORREF border, int penw = 2) {   // fill < 0 = outline only
    HBRUSH b = fill < 0 ? (HBRUSH)GetStockObject(NULL_BRUSH) : CreateSolidBrush((COLORREF)fill);
    HPEN p = CreatePen(PS_SOLID, penw, border); HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, p);
    RoundRect(dc, r.left, r.top, r.right, r.bottom, radius, radius); SelectObject(dc, ob);
    SelectObject(dc, op);
    if (fill >= 0) DeleteObject(b);
    DeleteObject(p);
}
static void fillRect(HDC dc, const RECT& r, COLORREF c) { HBRUSH b = CreateSolidBrush(c); FillRect(dc, &r, b); DeleteObject(b); }
static void line(HDC dc, int x1, int y1, int x2, int y2, COLORREF c, int w) {
    HPEN p = CreatePen(PS_SOLID, w, c); HGDIOBJ op = SelectObject(dc, p); MoveToEx(dc, x1, y1, NULL);
    LineTo(dc, x2, y2); SelectObject(dc, op); DeleteObject(p);
}
// One text function: single line, vertically centred (default) or word-wrapped (DT_WORDBREAK); extra = letter spacing.
static void txt(HDC dc, const string& s, RECT r, HFONT f, COLORREF c, UINT fmt = DT_LEFT, int extra = 0) {
    UINT flags = fmt | DT_NOPREFIX | DT_END_ELLIPSIS | ((fmt & DT_WORDBREAK) ? 0 : DT_VCENTER | DT_SINGLELINE);
    HGDIOBJ old = SelectObject(dc, f); SetTextColor(dc, c); SetTextCharacterExtra(dc, extra);
    DrawTextA(dc, s.c_str(), (int)s.size(), &r, flags); SetTextCharacterExtra(dc, 0); SelectObject(dc, old);
}
static int textWidth(HDC dc, HFONT f, const string& s) {
    HGDIOBJ old = SelectObject(dc, f); SIZE sz; GetTextExtentPoint32A(dc, s.c_str(), (int)s.size(), &sz);
    SelectObject(dc, old);
    return sz.cx;
}
static void drawButton(HDC dc, const RECT& r, const string& text, int action, bool on = true, COLORREF fill = C_WHITE,
    COLORREF tc = C_INK, int arg = 0) {
    rrect(dc, r, 40, !on ? C_OFF : hot(r) ? mix(fill, C_INK, 10) : fill, on ? C_INK : mix(C_INK, C_WHITE, 65));
    txt(dc, text, r, fBold, on ? tc : C_MUTED, DT_CENTER);
    if (on) addHit(r, action, arg);
}
static void drawRowBg(HDC dc, const RECT& r, bool selected, COLORREF c = C_WHITE) { if (selected || hot(r)) rrect(dc, r, 12, c, c, 1); }
static void drawMagnifier(HDC dc, int x, int y, COLORREF c) {
    HPEN p = CreatePen(PS_SOLID, 2, c);
    HGDIOBJ op = SelectObject(dc, p), ob = SelectObject(dc, GetStockObject(NULL_BRUSH));
    Ellipse(dc, x, y, x + 13, y + 13); MoveToEx(dc, x + 11, y + 11, NULL); LineTo(dc, x + 18, y + 18);
    SelectObject(dc, op); SelectObject(dc, ob); DeleteObject(p);
}
static void drawCross(HDC dc, int cx, int cy, int half, COLORREF c) {
    line(dc, cx - half, cy - half, cx + half, cy + half, c, 2);
    line(dc, cx + half, cy - half, cx - half, cy + half, c, 2);
}
static void drawPoly(HDC dc, const POINT* pts, int n, COLORREF fill, COLORREF edge, int penw = 1) {
    HBRUSH b = CreateSolidBrush(fill); HPEN p = CreatePen(PS_SOLID, penw, edge);
    HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, p); Polygon(dc, pts, n); SelectObject(dc, ob);
    SelectObject(dc, op); DeleteObject(b); DeleteObject(p);
}
static void drawStar(HDC dc, int cx, int cy, int rad, COLORREF fill) {
    POINT pts[10];
    for (int i = 0; i < 10; ++i) {
        double a = -3.14159265358979 / 2 + i * 3.14159265358979 / 5, rd = i % 2 ? rad * 0.45 : rad;
        pts[i] = { (LONG)(cx + cos(a) * rd + 0.5), (LONG)(cy + sin(a) * rd + 0.5) };
    }
    drawPoly(dc, pts, 10, fill, C_INK);
}

// Big home-page word: ONE fill colour with a dark outline.
static void drawHeroWord(HDC dc, const string& s, int cx, int top) {
    HGDIOBJ oldFont = SelectObject(dc, fHero); SIZE sz;
    GetTextExtentPoint32A(dc, s.c_str(), (int)s.size(), &sz); BeginPath(dc);
    TextOutA(dc, cx - sz.cx / 2, top, s.c_str(), (int)s.size()); EndPath(dc);
    HBRUSH b = CreateSolidBrush(C_LOGO); HPEN p = CreatePen(PS_SOLID, 4, C_INK);
    HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, p); StrokeAndFillPath(dc); SelectObject(dc, ob);
    SelectObject(dc, op); SelectObject(dc, oldFont); DeleteObject(b); DeleteObject(p);
}

// ---- window chrome: tabs, toolbar, frame ----
static void drawTab(HDC dc, int x, int w, const string& label, bool active, int action) {
    RECT hit = R(x, 30, x + w, 56); COLORREF fill = active ? C_TOOLBAR : mix(C_LAV, C_SKY, 35);
    if (!active && hot(hit)) fill = mix(fill, C_WHITE, 45);
    POINT pts[4] = { {x, 56}, {x + 12, 31}, {x + w - 12, 31}, {x + w, 56} };
    drawPoly(dc, pts, 4, fill, C_INK, 2);
    if (active) line(dc, x + 3, 56, x + w - 3, 56, C_TOOLBAR, 4);      // tab melts into the toolbar
    txt(dc, label, R(x + 14, 31, x + w - 14, 56), fChipB, C_INK, DT_CENTER); addHit(hit, action);
}
static void drawChrome(HDC dc) {
    rrect(dc, R(24, 16, 976, 684), 24, C_SKY, C_INK, 3);               // blue tab strip shows at the top
    rrect(dc, R(26, 70, 974, 682), 20, C_WHITE, C_WHITE, 1);           // white page
    fillRect(dc, R(26, 56, 974, 92), C_TOOLBAR);                       // toolbar
    line(dc, 26, 56, 974, 56, C_INK, 2); line(dc, 26, 92, 974, 92, C_INK, 2);
    bool dev = page == P_DEV;
    drawTab(dc, dev ? 44 : 186, dev ? 150 : 170, dev ? "Movix" : "Developer view", false, dev ? A_TAB_MAIN : A_TAB_DEV);
    drawTab(dc, dev ? 186 : 44, dev ? 170 : 150, dev ? "Developer view" : "Movix", true, dev ? A_TAB_DEV : A_TAB_MAIN);
    RECT mn = R(860, 32, 892, 54), mx = R(898, 32, 930, 54), cl = R(936, 32, 968, 54);       // minimise / maximise / close
    line(dc, 868, 44, 884, 44, hot(mn) ? C_WHITE : C_INK, 3); rrect(dc, R(907, 37, 921, 51), 4, -1, hot(mx) ? C_WHITE : C_INK, 2);
    drawCross(dc, 952, 43, 6, hot(cl) ? C_WHITE : C_INK); addHit(mn, A_MIN); addHit(mx, A_MAX); addHit(cl, A_CLOSE);
    // toolbar: back, forward, circular arrow = home
    RECT back = R(38, 60, 68, 88), home = R(102, 60, 132, 88); bool canBack = engine.history.size() > 1;
    COLORREF bc = canBack ? (hot(back) ? C_MUTED : C_INK) : mix(C_INK, C_TOOLBAR, 65);
    line(dc, 56, 67, 48, 74, bc, 3); line(dc, 48, 74, 56, 81, bc, 3);
    if (canBack) addHit(back, A_BACK);
    RECT fwd = R(70, 60, 100, 88); bool canFwd = !engine.forward.empty();
    COLORREF fc = canFwd ? (hot(fwd) ? C_MUTED : C_INK) : mix(C_INK, C_TOOLBAR, 65);
    line(dc, 80, 67, 88, 74, fc, 3); line(dc, 88, 74, 80, 81, fc, 3);
    if (canFwd) addHit(fwd, A_FORWARD);
    COLORREF hc = hot(home) ? C_MUTED : C_INK; HPEN p = CreatePen(PS_SOLID, 3, hc);
    HGDIOBJ op = SelectObject(dc, p); Arc(dc, 109, 67, 125, 83, 125, 72, 125, 77); SelectObject(dc, op);
    DeleteObject(p); line(dc, 123, 66, 126, 73, hc, 3); addHit(home, A_HOME);
    if (!compactBar()) {                                               // static address bar on the home page
        rrect(dc, R(150, 60, 790, 88), 60, C_WHITE, C_INK); drawMagnifier(dc, 168, 67, C_MUTED);
        txt(dc, "movix://search", R(196, 60, 600, 88), fBody, C_MUTED);
    }
    bool canStar = page == P_MOVIE && currentId >= 0;              // star = add the open movie to Watch next
    drawStar(dc, 812, 74, 10, canStar && currentWatchPos > 0 ? C_GOLD : C_WHITE);
    if (canStar) addHit(R(796, 60, 828, 88), A_ADD_WATCH);
}
static void drawSearchBox(HDC dc) {                                    // pill + suggestion dropdown
    RECT pill = pillRect(), box = pill;
    int rows = suggShown ? (int)suggIds.size() : 0, cy = (pill.top + pill.bottom) / 2;
    if (rows) box.bottom = pill.bottom + 8 + rows * 32 + 6;
    rrect(dc, box, rows ? 26 : 60, C_WHITE, C_INK, compactBar() ? 2 : 3);
    drawMagnifier(dc, pill.left + 18, cy - 8, C_INK);
    if (rows) addHit(box, A_NONE);                                     // clicks on the dropdown do not fall through
    if (!getSearchText().empty()) {
        RECT x = R(pill.right - 42, cy - 14, pill.right - 12, cy + 14);
        drawCross(dc, (x.left + x.right) / 2, cy, 5, hot(x) ? C_INK : C_MUTED); addHit(x, A_CLEAR);
    }
    if (rows) line(dc, pill.left + 16, pill.bottom + 2, pill.right - 16, pill.bottom + 2, mix(C_INK, C_WHITE, 75), 1);
    for (int i = 0; i < rows; ++i) {
        const Movie& m = engine.movies[suggIds[i]];
        RECT row = R(pill.left + 10, pill.bottom + 8 + i * 32, pill.right - 10, pill.bottom + 40 + i * 32);
        drawRowBg(dc, row, i == suggSel, mix(genreColor(m.genres[0]), C_WHITE, 45));
        drawMagnifier(dc, row.left + 14, row.top + 8, C_MUTED);
        txt(dc, m.title, R(row.left + 44, row.top, row.right - 90, row.bottom), fBold, C_INK);
        txt(dc, to_string(m.year), R(row.right - 90, row.top, row.right - 14, row.bottom), fBody, C_MUTED, DT_RIGHT);
        addHit(row, A_OPEN, m.id);
    }
}

// First 3 rows of the Watch next queue (then "+ N more"); shared by the home card and the movie-page panel.
static void drawWatchRows(HDC dc) {                     // up to 6 rows of the queue; the x removes that movie
    for (size_t i = 0; i < watchIds.size() && i < 6; ++i) {
        RECT row = R(524, 488 + (int)i * 26, 940, 510 + (int)i * 26), tr = R(row.left + 12, row.top, row.right - 36, row.bottom);
        RECT x = R(row.right - 32, row.top, row.right - 4, row.bottom);
        if (i == 5 && watchIds.size() > 6) { txt(dc, "+ " + to_string(watchIds.size() - 5) + " more", tr, fBody, C_MUTED); continue; }
        drawRowBg(dc, row, false);
        txt(dc, to_string(i + 1) + ".  " + shorten(engine.movies[watchIds[i]].title, 44), tr, fBody, C_INK);
        drawCross(dc, (x.left + x.right) / 2, (x.top + x.bottom) / 2, 5, hot(x) ? C_INK : C_MUTED);
        addHit(row, A_OPEN, watchIds[i]); addHit(x, A_REMOVE, watchIds[i]);
    }
}
static void drawChipRow(HDC dc, int y, const string& label, const List<int>& ids, const string& emptyText, COLORREF fill, int x0 = 150) {
    txt(dc, label, R(56, y, x0, y + 30), fBold, C_INK);
    if (ids.empty()) txt(dc, emptyText, R(x0, y, 960, y + 30), fBody, C_MUTED);
    int x = x0;
    for (int id : ids) {
        string t = shorten(engine.movies[id].title, 16);
        RECT r = R(x, y, x + textWidth(dc, fChip, t) + 28, y + 30);
        rrect(dc, r, 40, hot(r) ? mix(fill, C_INK, 10) : fill, C_INK); txt(dc, t, r, fChip, C_INK, DT_CENTER);
        addHit(r, A_OPEN, id); x = r.right + 8;
    }
}

// ---- home page (search engine look) ----
static void drawHome(HDC dc) {
    drawHeroWord(dc, "Movix", 500, 98);
    txt(dc, "Search a movie you like and get recommendations for what to watch next.", R(40, 206, 960, 230), fBody, C_MUTED, DT_CENTER);
    drawButton(dc, R(182, 304, 272, 336), "Search", A_SEARCH, true, C_SKY);
    drawButton(dc, R(282, 304, 378, 336), "Top pick", A_TOP_PICK, true, C_PINK);
    drawButton(dc, R(388, 304, 488, 336), "Add movie", A_ADD_PAGE, true, C_MINT);
    drawButton(dc, R(498, 304, 558, 336), "A-Z", A_AZ_PAGE, true, C_LAV);
    drawButton(dc, R(568, 304, 718, 336), "Help me choose", A_CHOOSE, true, C_BUTTER);
    drawButton(dc, R(728, 304, 818, 336), "Browse", A_TREE_PAGE, true, C_PEACH);
    if (!status.empty()) txt(dc, status, R(40, 340, 960, 360), fBody, C_MUTED, DT_CENTER);
    drawChipRow(dc, 366, "Trending", trendIds, "Nothing yet.", C_PEACH);
    drawChipRow(dc, 402, "Recent", recentIds, "Movies you open will appear here.", C_LAV);
    drawButton(dc, R(870, 402, 950, 432), "Back", A_BACK, engine.history.size() > 1);
    rrect(dc, R(48, 446, 488, 654), 24, mix(C_MINT, C_WHITE, 45), C_INK);            // card 1: top rated by genre
    txt(dc, "Top rated by genre", R(70, 454, 300, 476), fHead, C_INK);
    drawButton(dc, R(70, 482, 100, 510), "<", A_GENRE_PREV);
    txt(dc, genres[genreIdx], R(106, 482, 292, 510), fBold, C_INK, DT_CENTER);
    drawButton(dc, R(298, 482, 328, 510), ">", A_GENRE_NEXT);
    for (size_t i = 0; i < genreIds.size(); ++i) {
        const Movie& m = engine.movies[genreIds[i]];
        RECT row = R(62, 518 + (int)i * 26, 474, 542 + (int)i * 26); drawRowBg(dc, row, false);
        txt(dc, shorten(m.title, 38), R(row.left + 12, row.top, row.right - 70, row.bottom), fBody, C_INK);
        drawStar(dc, row.right - 52, (row.top + row.bottom) / 2, 7, C_GOLD);
        txt(dc, ratingText(m.rating), R(row.right - 44, row.top, row.right - 10, row.bottom), fBold, C_INK, DT_RIGHT);
        addHit(row, A_OPEN, m.id);
    }
    rrect(dc, R(512, 446, 952, 654), 24, mix(C_BUTTER, C_WHITE, 45), C_INK);         // card 2: watch next (queue)
    txt(dc, "Watch next", R(534, 454, 700, 476), fHead, C_INK);
    drawButton(dc, R(716, 450, 936, 478), "Mark first as watched", A_MARK_WATCHED, !watchIds.empty(), C_PEACH);
    if (watchIds.empty()) txt(dc, "Empty. Open a movie and add it to Watch next.", R(534, 494, 940, 520), fBody, C_MUTED);
    drawWatchRows(dc);
    txt(dc, LEGEND, R(40, 658, 960, 678), fChip, C_MUTED, DT_CENTER);
}

// ---- movie page (profile look) ----
static void drawMoviePage(HDC dc) {
    const Movie& m = engine.movies[currentId];
    COLORREF c1 = genreColor(m.genres[0]);
    auto na = [](const string& s) { return s.empty() ? string("Not added yet") : s; };
    fillRect(dc, R(27, 94, 973, 146), c1);                                           // banner
    txt(dc, "MOVIX", R(300, 94, 700, 146), fT2, C_INK, DT_CENTER, 12);
    string up = shorten(upper(m.title), 34);                                         // title: letter-spaced capitals
    int tw = textWidth(dc, fT2, up) + 3 * (int)up.size();
    txt(dc, up, R(56, 154, 700, 184), fT2, C_INK, DT_LEFT, 3);
    txt(dc, "(" + to_string(m.year) + ")", R(56 + tw + 10, 154, 56 + tw + 90, 184), fBody, C_MUTED);
    txt(dc, join(m.genres, "  |  "), R(56, 186, 700, 206), fBody, C_MUTED);
    rrect(dc, R(56, 216, 176, 376), 20, c1, C_INK); rrect(dc, R(64, 224, 104, 248), 40, C_WHITE, C_INK);   // poster
    txt(dc, ratingText(m.rating), R(64, 224, 104, 248), fBold, C_INK, DT_CENTER);
    txt(dc, m.title, R(64, 258, 168, 340), fBold, C_INK, DT_CENTER | DT_WORDBREAK);
    txt(dc, to_string(m.year), R(64, 346, 168, 368), fChip, C_INK, DT_CENTER);
    for (int i = 0; i < 5; ++i) drawStar(dc, 206 + i * 24, 226, 9, i < (int)(m.rating / 2 + 0.5) ? C_GOLD : C_WHITE);
    txt(dc, ratingText(m.rating) + " / 10   |   #" + to_string(currentRank) + " of " + to_string(engine.movies.size()) + " by rating   |   " +
        to_string(engine.searchCounts[m.id]) + " searches" +
        (engine.userRating(m.id) > 0 ? "   |   users " + ratingText(engine.userRating(m.id)) + " / 5" : ""), R(340, 214, 950, 238), fBody, C_MUTED);
    txt(dc, na(m.desc), R(196, 246, 950, 308), fBody, C_INK, DT_LEFT | DT_WORDBREAK);                // short description
    txt(dc, "DIRECTOR", R(196, 312, 280, 334), fChipB, C_MUTED); txt(dc, na(m.director), R(282, 312, 556, 334), fBody, C_INK);
    txt(dc, "WRITER", R(570, 312, 636, 334), fChipB, C_MUTED);   txt(dc, na(m.writer), R(640, 312, 950, 334), fBody, C_INK);
    txt(dc, "WHERE TO WATCH", R(196, 338, 330, 360), fChipB, C_MUTED); txt(dc, na(m.where), R(334, 338, 950, 360), fBody, C_INK);
    txt(dc, "CAST", R(196, 366, 250, 394), fChipB, C_MUTED);
    if (m.cast.empty()) txt(dc, "Not added yet", R(254, 366, 500, 394), fBody, C_INK);
    int cx = 254;
    for (size_t i = 0; i < m.cast.size() && i < 4; ++i) {                            // click a name to see that actor's other movies
        RECT r = R(cx, 366, cx + textWidth(dc, fChip, m.cast[i]) + 28, 394);
        rrect(dc, r, 40, m.cast[i] == castPick ? C_PINK : hot(r) ? mix(C_LAV, C_INK, 10) : C_LAV, C_INK);
        txt(dc, m.cast[i], r, fChip, C_INK, DT_CENTER); addHit(r, A_CAST, (int)i); cx = r.right + 8;
    }
    if (currentWatchPos > 0) drawButton(dc, R(56, 402, 276, 432), "REMOVE FROM WATCH NEXT", A_REMOVE, true, C_PEACH, C_INK, currentId);
    else drawButton(dc, R(56, 402, 276, 432), "ADD TO WATCH NEXT", A_ADD_WATCH, true, C_INK, C_WHITE);
    drawButton(dc, R(288, 402, 368, 432), "Back", A_BACK, engine.history.size() > 1, C_SKY);       // action buttons
    drawButton(dc, R(380, 402, 460, 432), "Home", A_HOME, true, C_MINT);
    drawButton(dc, R(472, 402, 572, 432), "Top pick", A_TOP_PICK, true, C_PINK);
    drawButton(dc, R(584, 402, 714, 432), "Reviews (" + to_string(engine.reviews[currentId]->size()) + ")", A_REVIEWS, true, C_BUTTER, C_INK, 1);
    drawButton(dc, R(726, 402, 846, 432), "Edit info", A_EDIT, true, C_LAV);
    rrect(dc, R(27, 470, 973, 682), 20, C_PINK, C_PINK, 1);                                       // related movies band
    fillRect(dc, R(27, 440, 973, 482), mix(C_LAV, C_WHITE, 50));                                  // message, or the picked actor's other movies
    if (!status.empty() || castPick.empty()) txt(dc, status.empty() ? "Tip: click a cast name to see their other movies." : status, R(56, 440, 944, 482), fChip, C_INK, DT_CENTER);
    else drawChipRow(dc, 446, castPick + " is also in:", castIds, "No other movies with them in Movix yet.", C_WHITE, 290);
    line(dc, 56, 506, 296, 506, C_INK, 2); line(dc, 704, 506, 944, 506, C_INK, 2);
    txt(dc, "RELATED MOVIES", R(300, 494, 700, 518), fHead, C_INK, DT_CENTER, 4);
    if (recs.empty()) txt(dc, "No related movies found.", R(56, 550, 944, 590), fBody, C_INK, DT_CENTER);
    int n = (int)recs.size(), startX = 500 - (n * 140 - 12) / 2;
    for (int i = 0; i < n; ++i) {
        const Movie& rm = engine.movies[recs[i].id];
        RECT card = R(startX + i * 140, 528, startX + i * 140 + 128, 660);
        COLORREF fill = genreColor(rm.genres[0]);
        rrect(dc, card, 18, hot(card) ? mix(fill, C_INK, 8) : fill, C_INK);
        txt(dc, rm.title, R(card.left + 8, card.top + 8, card.right - 8, card.top + 60), fChipB, C_INK, DT_LEFT | DT_WORDBREAK);
        drawStar(dc, card.left + 16, card.top + 71, 7, C_GOLD);
        txt(dc, ratingText(rm.rating), R(card.left + 28, card.top + 62, card.left + 66, card.top + 80), fChipB, C_INK);
        txt(dc, to_string(rm.year), R(card.left + 66, card.top + 62, card.right - 8, card.top + 80), fChip, C_INK, DT_RIGHT);
        txt(dc, "Shares: " + recs[i].shared, R(card.left + 8, card.top + 84, card.right - 8, card.bottom - 6), fChip, mix(C_INK, C_WHITE, 15),
            DT_LEFT | DT_WORDBREAK);
        addHit(card, A_OPEN, rm.id);
    }
}

// ---- add-movie page: 9 text boxes (real EDIT controls, see layoutEdit) + Save ----
static void drawAddPage(HDC dc) {
    static const char* FIELD[9] = { "Title", "Year", "Rating (0-10)", "Genres (a;b;c)", "Director", "Writer", "Cast (a;b;c)", "Where to watch", "Description" };
    txt(dc, editId >= 0 ? "Edit info of \"" + shorten(engine.movies[editId].title, 36) + "\" (title, year, rating, genres are locked)" : "Add a movie (it is saved to movies.txt)",
        R(56, 104, 900, 132), fHead, C_INK);
    for (int i = 0; i < 9; ++i) {
        txt(dc, FIELD[i], R(56, 140 + i * 44, 200, 172 + i * 44), fBold, C_INK);
        rrect(dc, R(206, 140 + i * 44, 916, 172 + i * 44 + (i == 8 ? 28 : 0)), 14, C_WHITE, C_INK);
    }
    drawButton(dc, R(206, 566, 356, 600), editId >= 0 ? "Save info" : "Save movie", A_SAVE, true, C_MINT);
    drawButton(dc, R(372, 566, 492, 600), "Cancel", A_HOME);
    txt(dc, status.empty() ? "Use ;  between genres / cast names.   Existing title + other boxes = updates that movie." : status, R(206, 608, 940, 632), fBody, C_MUTED);
}

// ---- A-Z page: pick a letter, the BST prefix search lists every title that starts with it ----
static void drawAzPage(HDC dc) {
    txt(dc, "Browse movies A-Z", R(56, 104, 400, 132), fHead, C_INK);
    for (int i = 0; i < 26; ++i) {
        RECT r = R(56 + i * 34, 140, 86 + i * 34, 170);
        rrect(dc, r, 12, azLetter == 'a' + i ? C_PINK : hot(r) ? mix(C_LAV, C_INK, 10) : C_LAV, C_INK);
        txt(dc, string(1, (char)('A' + i)), r, fBold, C_INK, DT_CENTER); addHit(r, A_LETTER, i);
    }
    txt(dc, azLetter ? to_string(azIds.size()) + " movies start with " + string(1, (char)toupper(azLetter)) : "Pick a letter to see its movies.", R(56, 180, 940, 206), fBody, C_MUTED);
    for (size_t i = 0; i < azIds.size() && i < 48; ++i) {
        const Movie& m = engine.movies[azIds[i]]; int cx = (int)(i / 16) * 296, cy = (int)(i % 16) * 26;
        RECT row = R(56 + cx, 214 + cy, 340 + cx, 236 + cy); drawRowBg(dc, row, false, mix(C_LAV, C_WHITE, 50));
        txt(dc, shorten(m.title, 24) + " (" + to_string(m.year) + ")", R(row.left + 8, row.top, row.right - 40, row.bottom), fBody, C_INK);
        txt(dc, ratingText(m.rating), R(row.right - 40, row.top, row.right - 6, row.bottom), fBold, C_INK, DT_RIGHT);
        addHit(row, A_OPEN, m.id);
    }
}

// ---- review page: click the stars, type a review, Post. Every movie keeps its reviews in a linked list ----
static void drawReviewPage(HDC dc) {
    const Movie& m = engine.movies[currentId]; List<Review> rv = engine.reviewsOf(currentId);
    txt(dc, "Reviews: " + shorten(m.title, 50), R(56, 104, 900, 132), fHead, C_INK);
    txt(dc, rv.empty() ? "No reviews yet - be the first!" : "Users rate it " + ratingText(engine.userRating(currentId)) + " / 5   (" + to_string(rv.size()) + " reviews)",
        R(56, 134, 900, 158), fBody, C_MUTED);
    txt(dc, "Your rating", R(56, 170, 170, 202), fBold, C_INK);
    for (int i = 0; i < 5; ++i) {
        RECT r = R(180 + i * 36, 170, 212 + i * 36, 202);
        drawStar(dc, r.left + 16, 186, hot(r) ? 14 : 12, i < pendingStars ? C_GOLD : C_WHITE); addHit(r, A_STAR, i + 1);
    }
    rrect(dc, R(56, 212, 716, 244), 14, C_WHITE, C_INK);              // the real edit box (hReview) sits inside this frame
    drawButton(dc, R(730, 212, 880, 244), "Post review", A_POST, true, C_MINT);
    txt(dc, status, R(56, 250, 940, 272), fBody, C_MUTED);
    txt(dc, "Newest first", R(56, 280, 400, 306), fHead, C_INK);
    for (size_t i = 0; i < rv.size() && i < 6; ++i) {
        const Review& r = rv[rv.size() - 1 - i]; RECT row = R(56, 312 + (int)i * 44, 944, 350 + (int)i * 44);
        rrect(dc, row, 14, mix(C_LAV, C_WHITE, 55), C_INK, 1); drawStar(dc, row.left + 22, (row.top + row.bottom) / 2, 9, C_GOLD);
        txt(dc, to_string(r.stars) + " / 5", R(row.left + 38, row.top, row.left + 100, row.bottom), fBold, C_INK);
        txt(dc, r.text.empty() ? "(no text)" : shorten(r.text, 90), R(row.left + 110, row.top, row.right - 10, row.bottom), fBody, C_INK);
    }
    drawButton(dc, R(56, 612, 226, 646), "Back to movie", A_REVIEWS, true, C_SKY);
}

// ---- decision tree page: answer Yes / No until a leaf (a genre) is reached ----
static void drawChoosePage(HDC dc) {
    Decision* n = dtree.current(); string path = dtree.path();
    txt(dc, "Help me choose a movie (decision tree)", R(56, 104, 900, 132), fHead, C_INK);
    txt(dc, path.empty() ? "Answer the questions and we will find a genre for you." : "Your answers: " + path, R(56, 138, 940, 162), fBody, C_MUTED);
    if (n->yes) {                                       // a question: two branches
        txt(dc, n->text, R(56, 190, 940, 240), fT2, C_INK, DT_CENTER);
        drawButton(dc, R(340, 270, 480, 310), "Yes", A_YES, true, C_MINT); drawButton(dc, R(520, 270, 660, 310), "No", A_NO, true, C_PINK);
    } else {                                            // a leaf: show the best movies of that genre
        txt(dc, "Your genre: " + n->text, R(56, 190, 940, 240), fT2, C_INK, DT_CENTER);
        List<int> best = engine.topRated(5, n->text);
        for (size_t i = 0; i < best.size(); ++i) {
            const Movie& m = engine.movies[best[i]]; RECT row = R(250, 260 + (int)i * 36, 750, 292 + (int)i * 36);
            rrect(dc, row, 14, hot(row) ? mix(C_LAV, C_INK, 10) : mix(C_LAV, C_WHITE, 40), C_INK);
            txt(dc, m.title + " (" + to_string(m.year) + ")", R(row.left + 14, row.top, row.right - 70, row.bottom), fBody, C_INK);
            txt(dc, ratingText(m.rating), R(row.right - 66, row.top, row.right - 12, row.bottom), fBold, C_INK, DT_RIGHT); addHit(row, A_OPEN, m.id);
        }
    }
    drawButton(dc, R(56, 590, 206, 624), "Undo", A_UNDO, dtree.depth() > 0, C_SKY);
    drawButton(dc, R(222, 590, 372, 624), "Start again", A_CHOOSE, true, C_BUTTER);
}

// ---- hierarchy page: preorder walk of the general tree; only open nodes show their kids ----
static void drawNode(HDC dc, GNode* n, int depth, int& y) {
    if (depth > 0) {
        bool leaf = n->movieId >= 0; RECT row = R(56 + (depth - 1) * 32, y, 620 + (depth - 1) * 32, y + 26);
        const Movie& m = engine.movies[leaf ? n->movieId : 0]; GenreEntry* g = depth == 2 ? engine.genreOf(n->name) : nullptr;
        rrect(dc, row, 12, hot(row) ? mix(PALETTE[depth], C_INK, 10) : mix(PALETTE[depth], C_WHITE, leaf ? 60 : 20), C_INK, 1);
        txt(dc, leaf ? m.title + " (" + to_string(m.year) + ")" : string(n->open ? "[-]  " : "[+]  ") + n->name + (g ? "   (" + to_string(g->movies.size()) + " movies)" : ""),
            R(row.left + 12, row.top, row.right - 60, row.bottom), leaf ? fBody : fBold, C_INK);
        if (leaf) txt(dc, ratingText(m.rating), R(row.right - 56, row.top, row.right - 10, row.bottom), fBold, C_INK, DT_RIGHT);
        addHit(row, A_NODE, (int)hRows.size()); hRows.push_back(n); y += 28;
    }
    if (n->open) for (GNode* k : n->kids) drawNode(dc, k, depth + 1, y);
}
static void drawTreePage(HDC dc) {
    txt(dc, "Browse by hierarchy (general tree): click a family, then a genre, then a movie", R(56, 104, 940, 132), fHead, C_INK);
    hRows.clear(); int y = 144; drawNode(dc, htree.root, 0, y);
}

// ---- developer tab ----
static string titles(const List<int>& ids, size_t limit) {
    string s;
    for (size_t i = 0; i < ids.size() && i < limit; ++i) s += (i ? ", " : "") + engine.movies[ids[i]].title;
    return s.empty() ? "-" : s;
}
static void drawDevPanel(HDC dc) {
    rrect(dc, R(48, 112, 952, 668), 24, mix(C_LAV, C_WHITE, 60), C_INK);
    txt(dc, "What the data structures hold right now", R(72, 122, 700, 150), fHead, C_INK);
    List<int> hist = engine.history.topFirst();                                        // top first
    char a[200], c[200], v[200];
    snprintf(a, sizeof a, "%-34s%d movies, height %d", "BST (title index)", engine.titleIndex.count, engine.titleIndex.height());
    snprintf(v, sizeof v, "%-34s%d genres (height %d), %d actors (height %d)", "AVL (genre and cast index)", engine.genreIndex.count,
        engine.genreIndex.height(), engine.castIndex.count, engine.castIndex.height());
    snprintf(c, sizeof c, "%-34sone per genre, %d genres", "Linked lists", (int)genres.size());
    List<string> lines = { a, v,
        "Max-heap (trending, top 3)        " + titles(engine.trending(3), 3),
        "Stack (history, top first)        " + titles(hist, 3),
        "Queue (watch next, front first)   " + titles(engine.watchNext.items(), 3), c,
        string("Smallest / largest title key   ") + engine.titleIndex.findMin()->key + "  /  " + engine.titleIndex.findMax()->key };
    if (!compareLines.empty()) {
        lines.push_back(""); lines.insert(lines.end(), compareLines.begin(), compareLines.end());
    }
    for (size_t i = 0; i < lines.size(); ++i) txt(dc, lines[i], R(72, 164 + (int)i * 26, 936, 188 + (int)i * 26), fMono, C_INK);
    static const char* TR[4] = { "Preorder", "Inorder", "Postorder", "Level order" };
    for (int i = 0; i < 4; ++i) drawButton(dc, R(72 + i * 160, 466, 222 + i * 160, 498), TR[i], A_TRAVERSE, true, C_SKY, C_INK, i);
    if (!travText.empty()) txt(dc, travText, R(72, 506, 936, 580), fMono, C_INK, DT_LEFT | DT_WORDBREAK);
    drawButton(dc, R(72, 596, 292, 630), "Run sorted-insert test", A_RUN_TEST, true, C_MINT);
}
static void paintAll(HDC dc) {
    hits.clear(); SetBkMode(dc, TRANSPARENT); fillRect(dc, R(0, 0, WIN_W, WIN_H), C_BACKDROP); drawChrome(dc);
    if (page == P_DEV) drawDevPanel(dc);
    else if (page == P_ADD) drawAddPage(dc);
    else if (page == P_AZ) drawAzPage(dc);
    else if (page == P_REVIEW) drawReviewPage(dc);
    else if (page == P_CHOOSE) drawChoosePage(dc);
    else if (page == P_TREE) drawTreePage(dc);
    else if (page == P_MOVIE) drawMoviePage(dc);
    else drawHome(dc);
    rrect(dc, R(24, 16, 976, 684), 24, -1, C_INK, 3);   // clean outer edge on top of everything
    drawSearchBox(dc);                                  // last, so the dropdown covers what is below it
}
static LRESULT CALLBACK EditProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    int n = (int)suggIds.size();
    if (m == WM_KEYDOWN) {
        if (w == VK_RETURN) {
            if (suggShown && suggSel >= 0 && suggSel < n) openMovie(suggIds[suggSel]);
            else doSearch();
            return 0;
        }
        if (w == VK_ESCAPE) { hideSuggestions(); redraw(); return 0; }
        if (suggShown && (w == VK_DOWN || w == VK_UP)) {
            suggSel = w == VK_DOWN ? (suggSel + 1) % n : (suggSel <= 0 ? n : suggSel) - 1; redraw();
            return 0;
        }
    }
    if (m == WM_CHAR && (w == VK_RETURN || w == VK_ESCAPE)) return 0;      // no beep
    return CallWindowProcA(oldEditProc, h, m, w, l);
}
static int hitIndexAt(int px, int py) {
    POINT p = { (LONG)((px - offX) / gScale), (LONG)((py - offY) / gScale) };
    for (int i = (int)hits.size() - 1; i >= 0; --i) if (PtInRect(&hits[i].r, p)) return i;      // last drawn = on top
    return -1;
}
static LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_CREATE:
        hMain = h;
        hEdit = CreateWindowExA(0, "EDIT", "", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 0, 0, 10, 10, h, (HMENU)(INT_PTR)ID_EDIT, hInstance, NULL);
        for (int i = 0; i < 9; ++i)                     // add-movie text boxes (hidden until that page is open)
            hForm[i] = CreateWindowExA(0, "EDIT", "", WS_CHILD | (i == 8 ? ES_MULTILINE | ES_AUTOVSCROLL : ES_AUTOHSCROLL), 0, 0, 10, 10, h,
                                       (HMENU)(INT_PTR)(ID_EDIT + 1 + i), hInstance, NULL);
        hReview = CreateWindowExA(0, "EDIT", "", WS_CHILD | ES_AUTOHSCROLL, 0, 0, 10, 10, h, (HMENU)(INT_PTR)(ID_EDIT + 20), hInstance, NULL);
        oldEditProc = (WNDPROC)SetWindowLongPtrA(hEdit, GWLP_WNDPROC, (LONG_PTR)EditProc); layoutEdit();
        return 0;
    case WM_COMMAND:
        if (LOWORD(w) == ID_EDIT && HIWORD(w) == EN_CHANGE && !settingText) {
            status.clear(); suggIds = engine.suggest(getSearchText(), 6); suggShown = !suggIds.empty();
            suggSel = -1; redraw();
        }
        return 0;
    case WM_CTLCOLOREDIT: case WM_CTLCOLORSTATIC:       // (read-only boxes use the STATIC message)
        SetTextColor((HDC)w, C_INK); SetBkColor((HDC)w, C_WHITE);
        return (LRESULT)brushField;
    case WM_ERASEBKGND: return 1;
    case WM_SIZE:                                       // keep the page centred and scaled (also when maximised)
        if (w == SIZE_MINIMIZED || !hEdit) return 0;
        gScale = max(0.3, min(LOWORD(l) / (double)WIN_W, HIWORD(l) / (double)WIN_H));
        offX = (LOWORD(l) - sc(WIN_W)) / 2; offY = (HIWORD(l) - sc(WIN_H)) / 2;
        DeleteObject(fEdit); DeleteObject(fEditS);
        fEdit = makeFont(sc(21), false, "Segoe UI"); fEditS = makeFont(sc(16), false, "Segoe UI");
        layoutEdit(); redraw();
        return 0;
    case WM_GETMINMAXINFO: {                            // maximise to the work area (do not cover the taskbar)
        MONITORINFO mi = { sizeof mi }; GetMonitorInfoA(MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST), &mi);
        MINMAXINFO* mm = (MINMAXINFO*)l; RECT wa = mi.rcWork, mon = mi.rcMonitor;
        mm->ptMaxPosition = { wa.left - mon.left, wa.top - mon.top }; mm->ptMaxSize = { wa.right - wa.left, wa.bottom - wa.top };
        return 0;
    }
    case WM_NCHITTEST: {                                // no title bar: drag the window by the tab strip / margins
        LRESULT r = DefWindowProcA(h, m, w, l);
        POINT p = { (short)LOWORD(l), (short)HIWORD(l) };
        if (r != HTCLIENT) return r;
        ScreenToClient(h, &p); double dx = (p.x - offX) / gScale, dy = (p.y - offY) / gScale;
        return hitIndexAt(p.x, p.y) < 0 && (dy < 56 || dx < 24 || dx > 976 || dy > 684) ? HTCAPTION : r;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc = BeginPaint(h, &ps), mem = CreateCompatibleDC(dc); RECT rc;
        GetClientRect(h, &rc); HBITMAP bmp = CreateCompatibleBitmap(dc, rc.right, rc.bottom);
        HGDIOBJ oldBmp = SelectObject(mem, bmp);
        fillRect(mem, rc, C_BACKDROP);                  // bars around the page when the window is not 10:7
        SetMapMode(mem, MM_ANISOTROPIC);                // draw in design units, scale to the window
        SetWindowExtEx(mem, WIN_W, WIN_H, NULL); SetViewportExtEx(mem, sc(WIN_W), sc(WIN_H), NULL); SetViewportOrgEx(mem, offX, offY, NULL);
        paintAll(mem); SetMapMode(mem, MM_TEXT); SetViewportOrgEx(mem, 0, 0, NULL); BitBlt(dc, 0, 0, rc.right, rc.bottom, mem, 0, 0, SRCCOPY);
        SelectObject(mem, oldBmp); DeleteObject(bmp); DeleteDC(mem); EndPaint(h, &ps);
        return 0;
    }
    case WM_MOUSEMOVE: {
        if (!tracking) {
            TRACKMOUSEEVENT t = { sizeof t, TME_LEAVE, h, 0 };
            TrackMouseEvent(&t); tracking = true;
        }
        int idx = hitIndexAt((short)LOWORD(l), (short)HIWORD(l));
        bool had = hasHover, now = idx >= 0 && hits[idx].action != A_NONE; RECT old = hoverRect;
        if (now) hoverRect = hits[idx].r;
        hasHover = now;
        if (had != now || (now && !EqualRect(&old, &hoverRect))) redraw();
        return 0;
    }
    case WM_MOUSELEAVE:
        tracking = false;
        if (hasHover) { hasHover = false; redraw(); }
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(l) == HTCLIENT && hasHover) { SetCursor(LoadCursor(NULL, MAKEINTRESOURCE(32649))); return TRUE; }     // hand
        break;
    case WM_LBUTTONDOWN: {
        int idx = hitIndexAt((short)LOWORD(l), (short)HIWORD(l));
        if (idx >= 0) { Hit hit = hits[idx]; onAction(hit.action, hit.arg); }
        else SetFocus(hEdit);
        return 0;
    }
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcA(h, m, w, l);
}
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nShow) {
    hInstance = hInst;
    if (!engine.load()) { MessageBoxA(NULL, "movies.txt was not found next to Movix.exe (or it is empty).", "Movix", MB_ICONERROR); return 1; }
    genres = engine.genreNames(); srand((unsigned)time(NULL));
    RECT work;                                          // fit the window on small screens (e.g. 1366 x 768 laptops)
    SystemParametersInfoA(SPI_GETWORKAREA, 0, &work, 0);
    double availH = work.bottom - work.top - 8, availW = work.right - work.left - 8;
    gScale = max(0.5, min(1.0, min(availH / WIN_H, availW / WIN_W))); int cw = sc(WIN_W), ch = sc(WIN_H);
    struct { HFONT* f; int px; bool bold; const char* face; } specs[] = {
        {&fHero, 76, true, "Segoe UI Black"}, {&fBody, 16, false, "Segoe UI"}, {&fBold, 16, true, "Segoe UI"}, {&fHead, 18, true, "Segoe UI"},
        {&fChip, 14, false, "Segoe UI"}, {&fChipB, 14, true, "Segoe UI"}, {&fT2, 20, true, "Segoe UI"}, {&fMono, 15, false, "Consolas"} };
    for (auto& sp : specs) *sp.f = makeFont(sp.px, sp.bold, sp.face);
    brushField = CreateSolidBrush(C_WHITE);
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WndProc; wc.hInstance = hInst; wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.lpszClassName = "MovixWindow"; RegisterClassA(&wc);
    HWND hwnd = CreateWindowExA(WS_EX_APPWINDOW, "MovixWindow", "Movix - Movie Recommendation System",
        WS_POPUP | WS_MINIMIZEBOX | WS_MAXIMIZEBOX | WS_SYSMENU | WS_CLIPCHILDREN,     // no system title bar: we draw our own
        work.left + (work.right - work.left - cw) / 2, work.top + (work.bottom - work.top - ch) / 2, cw, ch,
        NULL, NULL, hInst, NULL);
    refreshData(); ShowWindow(hwnd, nShow); UpdateWindow(hwnd); SetFocus(hEdit); MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg); DispatchMessageA(&msg);
    }
    return (int)msg.wParam;
}
