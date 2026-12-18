// ===========================================================================
//  Member3.h  --  MEMBER 3:  MAX-HEAP  +  EDIT DISTANCE  +  GENERAL TREE
// ===========================================================================
//  What is in this file
//    1. MaxHeap     : array-based max-heap of (score, movie id) pairs + heapTopK()
//    2. editDistance: how many letter changes turn one word into another
//    3. GeneralTree : the Browse hierarchy  Movix > family > genre > movies
//
//  Where the project uses them (see Engine.h, the part marked MEMBER 3)
//    - Every "top K" list uses the heap: Trending, Top rated by genre, Related movies,
//      Top pick, "Help me choose" result, Browse (best 5 movies of a genre)
//    - "Did you mean ...?" : editDistance() finds close titles, the heap picks the best 3
//    - Browse page : GeneralTree (open / close nodes)
//
//  Notes
//    - Needs List<T> (our vector replacement). It is defined in Engine.h BEFORE this
//      file is included, so do not compile this file alone.
// ===========================================================================
#ifndef MEMBER3_H
#define MEMBER3_H

// ---------------------------------------------------------------------------
// 1. MAX-HEAP  (array based: the children of index i are 2i+1 and 2i+2, the biggest item is at index 0)
//    An item is (score, movie id). The biggest score is on top.
// ---------------------------------------------------------------------------
typedef pair<double, int> ScoredItem;                    // (score, movie id)
typedef List<ScoredItem> Scored;

class MaxHeap
{
    ScoredItem* a;                                       // the heap itself (a plain array: it needs index jumps 2i+1, 2i+2)
    int n;                                               // how many items are still in the heap
    void siftDown(int i);                                // push item i down until both children are smaller

public:
    MaxHeap(const Scored& items);                        // O(n) build
    MaxHeap(const MaxHeap&) = delete;                    // the heap owns its array, so it cannot be copied
    MaxHeap& operator=(const MaxHeap&) = delete;
    ~MaxHeap();
    bool empty() const;
    ScoredItem pop();                                    // remove and return the biggest item, O(log n)
};

inline MaxHeap::MaxHeap(const Scored& items)
{
    n = (int)items.size();
    a = new ScoredItem[n + 1];
    int k = 0;
    for (size_t j = 0; j < items.size(); j++)            // copy the list into the array
    {
        a[k++] = items[j];
    }
    for (int i = n / 2 - 1; i >= 0; i--)                 // sift down every parent, from the middle up to the root
    {
        siftDown(i);
    }
}

inline MaxHeap::~MaxHeap()
{
    delete[] a;
}

inline void MaxHeap::siftDown(int i)
{
    while (true)
    {
        int left = 2 * i + 1;
        int right = 2 * i + 2;
        int big = i;
        if (left < n && a[big] < a[left])
        {
            big = left;
        }
        if (right < n && a[big] < a[right])
        {
            big = right;
        }
        if (big == i)                                    // both children are smaller: done
        {
            return;
        }
        swap(a[i], a[big]);
        i = big;
    }
}

inline bool MaxHeap::empty() const
{
    return n == 0;
}

inline ScoredItem MaxHeap::pop()
{
    ScoredItem top = a[0];
    n--;
    a[0] = a[n];                                         // move the last item to the root ...
    siftDown(0);                                         // ... and let it sink to its place
    return top;
}

// the k biggest items, biggest first (used for every "top K" list in the program)
inline Scored heapTopK(const Scored& items, int k)
{
    MaxHeap heap(items);
    Scored out;
    while (!heap.empty() && (int)out.size() < k)
    {
        out.push_back(heap.pop());
    }
    return out;
}

// ---------------------------------------------------------------------------
// 2. EDIT DISTANCE  (Levenshtein): the fewest inserts, deletes and replaces that turn a into b.
//    Dynamic programming: a table of costs, but only two rows are kept in memory.
//    Example: "incepton" -> "inception" = 1 (insert the letter i)
// ---------------------------------------------------------------------------
inline int editDistance(const string& a, const string& b)
{
    int* prev = new int[b.size() + 1];
    int* cur = new int[b.size() + 1];
    for (size_t j = 0; j <= b.size(); j++)
    {
        prev[j] = (int)j;
    }
    for (size_t i = 1; i <= a.size(); i++)
    {
        cur[0] = (int)i;
        for (size_t j = 1; j <= b.size(); j++)
        {
            int cost = (a[i - 1] == b[j - 1]) ? 0 : 1;
            cur[j] = min(min(prev[j] + 1, cur[j - 1] + 1), prev[j - 1] + cost);
        }
        swap(prev, cur);
    }
    int result = prev[b.size()];
    delete[] prev;
    delete[] cur;
    return result;
}

// ---------------------------------------------------------------------------
// 3. GENERAL TREE  (hierarchy: Movix > genre family > genre > best movies; a node can have any number of kids)
// ---------------------------------------------------------------------------
struct GNode
{
    string name;
    int movieId;                                         // -1 for family / genre nodes, the movie id for a movie leaf
    bool open;                                           // are the kids shown?
    GNode* parent;
    List<GNode*> kids;

    GNode()
    {
        movieId = -1;
        open = false;
        parent = nullptr;
    }
};

class GeneralTree
{
public:
    GNode* root;

    GeneralTree();                                       // builds the families and genres
    GeneralTree(const GeneralTree&) = delete;
    GeneralTree& operator=(const GeneralTree&) = delete;
    ~GeneralTree();
    GNode* addKid(GNode* p, const string& name, int movieId = -1);   // new last child of p
    void clearKids(GNode* n);                            // delete every kid of n (used before a genre is opened again)

private:
    static void destroy(GNode* n);
};

inline GeneralTree::GeneralTree()
{
    root = new GNode();
    root->name = "Movix";
    root->open = true;

    GNode* real = addKid(root, "Real life");
    addKid(real, "Drama");
    addKid(real, "Biography");
    addKid(real, "History");
    addKid(real, "War");
    addKid(real, "Sport");
    addKid(real, "Crime");

    GNode* fun = addKid(root, "Light and fun");
    addKid(fun, "Comedy");
    addKid(fun, "Family");
    addKid(fun, "Animation");
    addKid(fun, "Music");
    addKid(fun, "Romance");

    GNode* thrills = addKid(root, "Thrills");
    addKid(thrills, "Action");
    addKid(thrills, "Adventure");
    addKid(thrills, "Thriller");
    addKid(thrills, "Horror");
    addKid(thrills, "Mystery");
    addKid(thrills, "Western");

    GNode* other = addKid(root, "Other worlds");
    addKid(other, "Sci-Fi");
    addKid(other, "Fantasy");
}

inline GeneralTree::~GeneralTree()
{
    destroy(root);
}

inline GNode* GeneralTree::addKid(GNode* p, const string& name, int movieId)
{
    GNode* n = new GNode();
    n->name = name;
    n->movieId = movieId;
    n->parent = p;
    p->kids.push_back(n);
    return n;
}

inline void GeneralTree::clearKids(GNode* n)
{
    for (size_t i = 0; i < n->kids.size(); i++)
    {
        destroy(n->kids[i]);
    }
    n->kids.clear();
}

inline void GeneralTree::destroy(GNode* n)               // delete all kids first, then the node itself
{
    for (size_t i = 0; i < n->kids.size(); i++)
    {
        destroy(n->kids[i]);
    }
    delete n;
}

#endif
