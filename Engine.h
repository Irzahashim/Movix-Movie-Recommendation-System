// ===========================================================================
//  Engine.h  --  SHARED FILE  (the backend glue: nobody owns it alone)
// ===========================================================================
//  Movix = movie search + recommendation system.  Backend files:
//
//    Member1.h : Linked List + AVL Tree        -> genre index, cast index, BST vs AVL test
//    Member2.h : BST + Queue                   -> search, autocomplete, A-Z page, traversals, Watch next
//    Member3.h : Max-Heap + Edit Distance      -> every top-K list, recommendations, "Did you mean",
//                + General Tree                   Browse hierarchy
//    Member4.h : Stack + Review Linked List    -> Back/Forward history, Recent, Reviews,
//                + Decision Tree                  "Help me choose"
//    Engine.h  : this file. Movie data, reading/writing movies.txt and the Engine class that
//                connects all the structures. Each part is marked with its member.
//    main.cpp  : the Windows screen (front end). Run the program from this file.
//
//  Include order matters:  helpers (List, strings)  ->  Member1..4  ->  Engine class.
//  The member files need List<T>, so they are included below the List helper.
// ===========================================================================
#ifndef ENGINE_H
#define ENGINE_H

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <sstream>
#include <string>
#include <utility>
using namespace std;

// ===========================================================================
//  HELPERS (not part of the viva):  List<T> = our own replacement for std::vector
//  (a doubly linked list with iterators), and a few string functions.
// ===========================================================================
// ---------------------------------------------------------------------------
// 1b. DOUBLY LINKED LIST  (replaces std::vector everywhere in this program)
//     head + tail pointers, so adding / removing at the END is O(1).
//     list[i] starts from the closest of head, tail or the place it reached last time,
//     so loops like  for (i = 0; i < list.size(); i++) list[i]  stay fast.
// ---------------------------------------------------------------------------
template <typename T>
struct DNode
{
    T data;
    DNode* prev;
    DNode* next;

    DNode(const T& d) : data(d)
    {
        prev = NULL;
        next = NULL;
    }
};

template <typename T>
class List
{
    DNode<T>* head;
    DNode<T>* tail;
    size_t count;
    mutable DNode<T>* cursor;                            // the node that list[i] reached the last time ...
    mutable size_t cursorIndex;                          // ... and its index
    DNode<T>* nodeAt(size_t i) const;                    // walk to node number i from the closest known place

public:
    template <typename U>
    class Iter                                           // one class for iterator (U = T) and const_iterator (U = const T)
    {
    public:
        typedef std::bidirectional_iterator_tag iterator_category;
        typedef T value_type;
        typedef std::ptrdiff_t difference_type;
        typedef U* pointer;
        typedef U& reference;
        DNode<T>* node;                                  // NULL = the place after the last node (end)
        DNode<T>* tailNode;                              // so that -- also works on end()

        Iter(DNode<T>* n, DNode<T>* t)
        {
            node = n;
            tailNode = t;
        }
        U& operator*() const
        {
            return node->data;
        }
        U* operator->() const
        {
            return &node->data;
        }
        Iter& operator++()
        {
            node = node->next;
            return *this;
        }
        Iter operator++(int)
        {
            Iter old = *this;
            node = node->next;
            return old;
        }
        Iter& operator--()
        {
            node = (node == NULL) ? tailNode : node->prev;
            return *this;
        }
        Iter operator--(int)
        {
            Iter old = *this;
            node = (node == NULL) ? tailNode : node->prev;
            return old;
        }
        bool operator==(const Iter& o) const
        {
            return node == o.node;
        }
        bool operator!=(const Iter& o) const
        {
            return node != o.node;
        }
    };
    typedef Iter<T> iterator;
    typedef Iter<const T> const_iterator;
    typedef std::reverse_iterator<iterator> reverse_iterator;
    typedef std::reverse_iterator<const_iterator> const_reverse_iterator;

    List();
    List(std::initializer_list<T> init);                 // List<int> a = { 1, 2, 3 };
    template <typename It> List(It first, It stop);      // copy of the range [first, stop)
    List(const List& other);                             // deep copy: every node is copied
    List(List&& other);                                  // steal the nodes of a temporary list
    List& operator=(const List& other);
    List& operator=(List&& other);
    ~List();
    void push_back(const T& v);                          // insert at the end, O(1)
    void pop_back();                                     // delete the last node, O(1) (list must not be empty)
    void clear();                                        // delete every node
    T& back();
    const T& back() const;
    size_t size() const;
    bool empty() const;
    T& operator[](size_t i);
    const T& operator[](size_t i) const;
    template <typename It> void insert(iterator pos, It first, It stop);   // copies of [first, stop) go in front of pos
    iterator begin();
    iterator end();
    const_iterator begin() const;
    const_iterator end() const;
    reverse_iterator rbegin();
    reverse_iterator rend();
    const_reverse_iterator rbegin() const;
    const_reverse_iterator rend() const;
};

template <typename T>
List<T>::List()
{
    head = NULL;
    tail = NULL;
    count = 0;
    cursor = NULL;
    cursorIndex = 0;
}

template <typename T>
List<T>::List(std::initializer_list<T> init)
{
    head = NULL;
    tail = NULL;
    count = 0;
    cursor = NULL;
    cursorIndex = 0;
    for (const T& v : init)
    {
        push_back(v);
    }
}

template <typename T>
template <typename It>
List<T>::List(It first, It stop)
{
    head = NULL;
    tail = NULL;
    count = 0;
    cursor = NULL;
    cursorIndex = 0;
    for (; first != stop; ++first)
    {
        push_back(*first);
    }
}

template <typename T>
List<T>::List(const List& other)
{
    head = NULL;
    tail = NULL;
    count = 0;
    cursor = NULL;
    cursorIndex = 0;
    for (DNode<T>* n = other.head; n != NULL; n = n->next)
    {
        push_back(n->data);
    }
}

template <typename T>
List<T>::List(List&& other)
{
    head = other.head;
    tail = other.tail;
    count = other.count;
    cursor = NULL;
    cursorIndex = 0;
    other.head = NULL;
    other.tail = NULL;
    other.count = 0;
    other.cursor = NULL;
}

template <typename T>
List<T>& List<T>::operator=(const List& other)
{
    if (this != &other)
    {
        clear();
        for (DNode<T>* n = other.head; n != NULL; n = n->next)
        {
            push_back(n->data);
        }
    }
    return *this;
}

template <typename T>
List<T>& List<T>::operator=(List&& other)
{
    if (this != &other)
    {
        clear();
        head = other.head;
        tail = other.tail;
        count = other.count;
        other.head = NULL;
        other.tail = NULL;
        other.count = 0;
        other.cursor = NULL;
    }
    return *this;
}

template <typename T>
List<T>::~List()
{
    clear();
}

template <typename T>
void List<T>::push_back(const T& v)
{
    DNode<T>* n = new DNode<T>(v);
    n->prev = tail;
    if (tail == NULL)                                    // empty list: the new node is head and tail
    {
        head = n;
    }
    else
    {
        tail->next = n;
    }
    tail = n;
    count++;
}

template <typename T>
void List<T>::pop_back()
{
    DNode<T>* n = tail;
    tail = n->prev;
    if (tail == NULL)                                    // the list became empty
    {
        head = NULL;
    }
    else
    {
        tail->next = NULL;
    }
    if (cursor == n)
    {
        cursor = NULL;
    }
    delete n;
    count--;
}

template <typename T>
void List<T>::clear()
{
    while (head != NULL)
    {
        DNode<T>* n = head;
        head = n->next;
        delete n;
    }
    tail = NULL;
    count = 0;
    cursor = NULL;
}

template <typename T>
T& List<T>::back()
{
    return tail->data;
}

template <typename T>
const T& List<T>::back() const
{
    return tail->data;
}

template <typename T>
size_t List<T>::size() const
{
    return count;
}

template <typename T>
bool List<T>::empty() const
{
    return count == 0;
}

template <typename T>
DNode<T>* List<T>::nodeAt(size_t i) const
{
    size_t fromHead = i;
    size_t fromTail = count - 1 - i;
    size_t fromCursor = count;                           // (bigger than the other two when there is no cursor)
    if (cursor != NULL)
    {
        fromCursor = (i > cursorIndex) ? i - cursorIndex : cursorIndex - i;
    }
    DNode<T>* n;
    size_t k;
    if (cursor != NULL && fromCursor <= fromHead && fromCursor <= fromTail)
    {
        n = cursor;
        k = cursorIndex;
    }
    else if (fromHead <= fromTail)
    {
        n = head;
        k = 0;
    }
    else
    {
        n = tail;
        k = count - 1;
    }
    while (k < i)
    {
        n = n->next;
        k++;
    }
    while (k > i)
    {
        n = n->prev;
        k--;
    }
    cursor = n;
    cursorIndex = k;
    return n;
}

template <typename T>
T& List<T>::operator[](size_t i)
{
    return nodeAt(i)->data;
}

template <typename T>
const T& List<T>::operator[](size_t i) const
{
    return nodeAt(i)->data;
}

template <typename T>
template <typename It>
void List<T>::insert(iterator pos, It first, It stop)
{
    for (; first != stop; ++first)
    {
        DNode<T>* n = new DNode<T>(*first);
        DNode<T>* after = pos.node;                      // NULL = insert at the end
        DNode<T>* before = (after == NULL) ? tail : after->prev;
        n->prev = before;
        n->next = after;
        if (before == NULL)
        {
            head = n;
        }
        else
        {
            before->next = n;
        }
        if (after == NULL)
        {
            tail = n;
        }
        else
        {
            after->prev = n;
        }
        count++;
    }
    cursor = NULL;                                       // the indexes changed
}

template <typename T>
typename List<T>::iterator List<T>::begin()
{
    return iterator(head, tail);
}

template <typename T>
typename List<T>::iterator List<T>::end()
{
    return iterator(NULL, tail);
}

template <typename T>
typename List<T>::const_iterator List<T>::begin() const
{
    return const_iterator(head, tail);
}

template <typename T>
typename List<T>::const_iterator List<T>::end() const
{
    return const_iterator(NULL, tail);
}

template <typename T>
typename List<T>::reverse_iterator List<T>::rbegin()
{
    return reverse_iterator(end());
}

template <typename T>
typename List<T>::reverse_iterator List<T>::rend()
{
    return reverse_iterator(begin());
}

template <typename T>
typename List<T>::const_reverse_iterator List<T>::rbegin() const
{
    return const_reverse_iterator(end());
}

template <typename T>
typename List<T>::const_reverse_iterator List<T>::rend() const
{
    return const_reverse_iterator(begin());
}

// ---- small string helpers ----
static string lower(string s)
{
    for (size_t i = 0; i < s.size(); i++)
    {
        s[i] = (char)tolower((unsigned char)s[i]);
    }
    return s;
}

static string upper(string s)
{
    for (size_t i = 0; i < s.size(); i++)
    {
        s[i] = (char)toupper((unsigned char)s[i]);
    }
    return s;
}

static string trim(const string& s)
{
    size_t a = s.find_first_not_of(" \t\r\n");
    size_t b = s.find_last_not_of(" \t\r\n");
    if (a == string::npos)
    {
        return "";
    }
    return s.substr(a, b - a + 1);
}

static List<string> split(const string& s, char d)     // "a;b;c" -> {a, b, c}  (empty pieces of ; lists are dropped)
{
    List<string> out;
    string cur;
    stringstream ss(s + d);
    while (getline(ss, cur, d))
    {
        if (d != ';' || !trim(cur).empty())
        {
            out.push_back(trim(cur));
        }
    }
    return out;
}

static string join(const List<string>& v, const string& sep)   // {a, b, c} -> "a<sep>b<sep>c"
{
    string s;
    for (size_t i = 0; i < v.size(); i++)
    {
        if (i > 0)
        {
            s += sep;
        }
        s += v[i];
    }
    return s;
}

// ---------------------------------------------------------------------------
//  The four member files (data structures)
// ---------------------------------------------------------------------------
#include "Member1.h"                                     // Linked List + AVL Tree
#include "Member2.h"                                     // Queue + BST
#include "Member3.h"                                     // Max-Heap + Edit Distance + General Tree
#include "Member4.h"                                     // Stack + Review list + Decision Tree

// ===== Movie data =====
static const char* REVIEW_FILE = "reviews.txt";          // Title|stars|text  (one line per review)
static const char* MOVIE_FILE = "movies.txt";            // Title|Year|Genres|Rating|Popularity|Director|Writer|Cast|Where to watch|Description  (lists use ;)

struct Movie
{
    int id;
    string title;
    int year;
    List<string> genres;
    double rating;
    string director;
    string writer;
    string where;
    string desc;
    List<string> cast;
};

struct Rec                                               // recommended movie + the genres it shares with the picked one
{
    int id;
    string shared;
};

// ===========================================================================
//  THE ENGINE  (backend logic: uses all the structures from the 4 member files)
//  Every part below says which member it belongs to.
// ===========================================================================
class Engine
{
public:
    List<Movie> movies;                                  // index == movie id
    List<int> searchCounts;                              // how often each movie was opened
    BST titleIndex;                                      // [Member 2]  lower-case title -> movie id
    AVLTree genreIndex;                                  // [Member 1]  lower-case genre -> linked list of movie ids
    AVLTree castIndex;                                   // [Member 1]  lower-case actor name -> linked list of movie ids
    List<ReviewList*> reviews;                           // [Member 4]  one linked list of reviews per movie (index == movie id)
    Queue<string> loadQueue;                             // [Member 2]  lines of movies.txt waiting to be indexed
    Stack history;                                       // [Member 4]  movie ids, top = movie on screen
    Stack forward;                                       // [Member 4]  movies we went Back from
    Queue<int> watchNext;                                // [Member 2]  movie ids, front = watch first

    ~Engine()
    {
        List<AVLNode*> g = genreIndex.inorder();
        for (size_t i = 0; i < g.size(); i++)
        {
            delete g[i]->value;
        }
        List<AVLNode*> c = castIndex.inorder();
        for (size_t i = 0; i < c.size(); i++)
        {
            delete c[i]->value;
        }
        for (size_t i = 0; i < reviews.size(); i++)
        {
            delete reviews[i];
        }
    }

    // =======================================================================
    //  SHARED PART (everyone should understand it): reading and writing the text files
    // =======================================================================
    bool load()
    {
        ifstream fin(MOVIE_FILE);
        string line;
        while (getline(fin, line))
        {
            if (!trim(line).empty())
            {
                loadQueue.enqueue(line);                 // [Member 2] lines wait in the queue ...
            }
        }
        while (!loadQueue.empty())
        {
            addLine(loadQueue.dequeue());                // ... and are indexed in order
        }
        loadReviews();
        return !movies.empty();
    }

    void saveAll()                                       // rewrite movies.txt from memory (after a movie was added or edited)
    {
        ofstream out(MOVIE_FILE);
        for (size_t i = 0; i < movies.size(); i++)
        {
            const Movie& m = movies[i];
            out << m.title << '|' << m.year << '|' << join(m.genres, ";") << '|' << m.rating << '|' << searchCounts[m.id] << '|';
            out << m.director << '|' << m.writer << '|' << join(m.cast, ";") << '|' << m.where << '|' << m.desc << '\n';
        }
    }

    int addLine(const string& line)                      // one line of movies.txt -> Movie; returns its id (-1 if the line is bad)
    {
        List<string> f = split(line, '|');
        if (f.size() < 10 || f[0].empty())
        {
            return -1;
        }
        Movie m{ (int)movies.size(), f[0], atoi(f[1].c_str()), split(f[2], ';'), atof(f[3].c_str()), f[5], f[6], f[8], f[9], split(f[7], ';') };
        if (m.genres.empty())
        {
            m.genres.push_back("Other");
        }
        string key = lower(m.title);
        if (titleIndex.search(key) != nullptr)
        {
            key += " (" + to_string(m.year) + ")";       // remake with the same title
        }
        movies.push_back(m);
        searchCounts.push_back(atoi(f[4].c_str()));
        titleIndex.insert(key, m.id);                    // [Member 2] title -> BST
        reviews.push_back(new ReviewList());             // [Member 4] an empty review list for this movie
        for (size_t i = 0; i < m.genres.size(); i++)
        {
            link(genreIndex, m.genres[i], m.id);         // [Member 1] genre -> AVL + linked list
        }
        for (size_t i = 0; i < m.cast.size(); i++)
        {
            link(castIndex, m.cast[i], m.id);            // [Member 1] actor -> AVL + linked list
        }
        return m.id;
    }

    void setInfo(int id, const string& dir, const string& wr, const string& cast, const string& where, const string& desc)   // fill in missing info
    {
        Movie& m = movies[id];
        m.director = dir;
        m.writer = wr;
        m.where = where;
        m.desc = desc;
        List<string> names = split(cast, ';');
        for (size_t i = 0; i < names.size(); i++)
        {
            if (std::find(m.cast.begin(), m.cast.end(), names[i]) == m.cast.end())   // a new actor joins the cast tree
            {
                link(castIndex, names[i], id);
            }
        }
        m.cast = names;
    }

    // =======================================================================
    //  MEMBER 1:  AVL TREE + LINKED LIST
    //  Genre index and cast index, and the BST vs AVL test of the developer tab
    // =======================================================================

    // put a movie id into the linked list of a genre / an actor (the AVL node is created the first time)
    static void link(AVLTree& t, const string& name, int id)
    {
        AVLNode* n = t.search(lower(name));
        if (n == nullptr)
        {
            GenreEntry* e = new GenreEntry();
            e->name = name;
            t.insert(lower(name), e);
            n = t.search(lower(name));
        }
        n->value->movies.addLast(id);
    }

    List<int> moviesOf(const string& actor)              // all movies of an actor (walks the actor's linked list)
    {
        AVLNode* n = castIndex.search(lower(actor));
        if (n == nullptr)
        {
            return List<int>();
        }
        return n->value->movies.toList();
    }

    GenreEntry* genreOf(const string& g)
    {
        AVLNode* n = genreIndex.search(lower(g));
        if (n == nullptr)
        {
            return nullptr;
        }
        return n->value;
    }

    List<string> genreNames() const                      // inorder walk of the genre AVL tree = alphabetical
    {
        List<string> out;
        List<AVLNode*> all = genreIndex.inorder();
        for (size_t i = 0; i < all.size(); i++)
        {
            out.push_back(all[i]->value->name);
        }
        return out;
    }

    // sorted insertion is the worst case for a BST: it turns into a linked list. The AVL tree stays balanced.
    List<string> compareTrees()
    {
        BST sortedBst;
        AVLTree sortedAvl;
        List<BSTNode*> all = titleIndex.inorder();
        for (size_t i = 0; i < all.size(); i++)
        {
            sortedBst.insert(all[i]->key, 0);            // the same titles, inserted A to Z
            sortedAvl.insert(all[i]->key, nullptr);
        }
        List<string> lines;
        lines.push_back("Test: the same " + to_string(titleIndex.count) + " titles inserted in alphabetical order (worst case)");
        lines.push_back("  BST (file order) height " + to_string(titleIndex.height()) + "   |   BST (A to Z) height " + to_string(sortedBst.height()) +
                        "   |   AVL (A to Z) height " + to_string(sortedAvl.height()));
        lines.push_back("  The BST became a chain (a linked list); the AVL tree balanced itself with " + to_string(sortedAvl.rotations) + " rotations.");
        return lines;
    }

    // =======================================================================
    //  MEMBER 2:  BST + QUEUE
    //  Search, autocomplete (A-Z page uses it too), Watch next list
    // =======================================================================
    int find(const string& text)                         // exact title (BST search)
    {
        BSTNode* n = titleIndex.search(lower(trim(text)));
        if (n == nullptr)
        {
            return -1;
        }
        return n->value;
    }

    List<int> suggest(const string& text, int limit) const    // autocomplete: BST prefix search
    {
        List<int> out;
        string p = lower(trim(text));
        if (p.empty())
        {
            return out;
        }
        List<BSTNode*> found = titleIndex.prefixSearch(p, limit);
        for (size_t i = 0; i < found.size(); i++)
        {
            out.push_back(found[i]->value);
        }
        return out;
    }

    bool watchAdd(int id)                                // join the back of the Watch next queue
    {
        if (watchNext.contains(id))
        {
            return false;
        }
        watchNext.enqueue(id);
        return true;
    }

    int watchDone()                                      // the first movie in line was watched
    {
        if (watchNext.empty())
        {
            return -1;
        }
        return watchNext.dequeue();
    }

    // =======================================================================
    //  MEMBER 3:  MAX-HEAP + EDIT DISTANCE + GENERAL TREE
    //  Every "top K" list, recommendations, "Did you mean"
    // =======================================================================

    // the max-heap behind every "top K" list: ids of the k biggest scores
    static List<int> best(const Scored& items, int k)
    {
        List<int> out;
        Scored top = heapTopK(items, k);
        for (size_t i = 0; i < top.size(); i++)
        {
            out.push_back(top[i].second);
        }
        return out;
    }

    List<int> trending(int k) const                      // most opened movies
    {
        Scored items;
        for (size_t i = 0; i < searchCounts.size(); i++)
        {
            if (searchCounts[i] > 0)
            {
                items.push_back({ (double)searchCounts[i], (int)i });
            }
        }
        return best(items, k);
    }

    List<int> topRated(int k, const string& genre)       // genre "" = all movies
    {
        List<int> ids;
        if (genre.empty())
        {
            for (size_t i = 0; i < movies.size(); i++)
            {
                ids.push_back((int)i);
            }
        }
        else
        {
            GenreEntry* e = genreOf(genre);
            if (e != nullptr)
            {
                ids = e->movies.toList();                // walk the genre's linked list
            }
        }
        Scored items;
        for (size_t i = 0; i < ids.size(); i++)
        {
            items.push_back({ movies[ids[i]].rating, ids[i] });
        }
        return best(items, k);
    }

    // score = 10 * shared genres + rating; the candidates come from the genre linked lists
    List<Rec> recommend(int id, int k)
    {
        double* scores = new double[movies.size() + 1]();
        string* shared = new string[movies.size() + 1];
        for (size_t g = 0; g < movies[id].genres.size(); g++)
        {
            string genre = movies[id].genres[g];
            GenreEntry* e = genreOf(genre);
            if (e == nullptr)
            {
                continue;
            }
            List<int> sameGenre = e->movies.toList();    // walk the linked list of this genre
            for (size_t j = 0; j < sameGenre.size(); j++)
            {
                int other = sameGenre[j];
                if (other == id)
                {
                    continue;
                }
                if (!shared[other].empty())
                {
                    shared[other] += ", ";
                }
                shared[other] += genre;
                scores[other] += 10;
            }
        }
        Scored items;
        for (size_t i = 0; i < movies.size(); i++)
        {
            if (!shared[i].empty())
            {
                items.push_back({ scores[i] + movies[i].rating, (int)i });
            }
        }
        List<Rec> out;
        List<int> top = best(items, k);
        for (size_t i = 0; i < top.size(); i++)
        {
            out.push_back({ top[i], shared[top[i]] });
        }
        delete[] scores;
        delete[] shared;
        return out;
    }

    int topPick()                                        // a random movie among the 25 best rated
    {
        List<int> top = topRated(25, "");
        return top[rand() % (int)top.size()];
    }

    List<int> didYouMean(const string& text, int k) const     // edit distance + heap
    {
        string t = lower(trim(text));
        int limit = max(2, (int)t.size() / 3);
        Scored items;
        List<BSTNode*> all = titleIndex.inorder();
        for (size_t i = 0; i < all.size(); i++)
        {
            int d = editDistance(t, all[i]->key);
            if (d <= limit)
            {
                items.push_back({ -d, all[i]->value });  // smaller distance = bigger score
            }
        }
        return best(items, k);
    }

    // =======================================================================
    //  MEMBER 4:  STACK + LINKED LIST (REVIEWS) + DECISION TREE
    //  Back / Forward history, Recent movies, Reviews
    //  (the Decision tree itself is the class DecisionTree in Member4.h)
    // =======================================================================

    // ---- history (two stacks: Back and Forward) ----
    void open(int id)
    {
        searchCounts[id]++;
        if (history.empty() || history.peek() != id)
        {
            history.push(id);
            forward.clear();                             // opening a new movie ends the Forward chain
        }
    }

    int goBack()
    {
        if (history.size() < 2)
        {
            return -1;
        }
        forward.push(history.peek());                    // the current movie moves to the Forward stack
        history.pop();
        return history.peek();                           // the previous movie is now on top
    }

    int goForward()
    {
        if (forward.empty())
        {
            return -1;
        }
        int id = forward.peek();
        forward.pop();
        history.push(id);                                // bring it back
        return id;
    }

    List<int> recent(int k) const                        // last k different movies, newest first (not the current one)
    {
        List<int> out;
        List<int> h = history.topFirst();                // h[0] is the movie on screen
        for (size_t i = 1; i < h.size() && (int)out.size() < k; i++)
        {
            if (std::find(out.begin(), out.end(), h[i]) == out.end())
            {
                out.push_back(h[i]);
            }
        }
        return out;
    }

    // ---- reviews: one linked list per movie ----
    void addReview(int id, int stars, const string& text)     // the new review goes to the end of this movie's list (and reviews.txt)
    {
        reviews[id]->addLast({ stars, text });
        ofstream out(REVIEW_FILE, ios::app);
        out << movies[id].title << '|' << stars << '|' << text << '\n';
    }

    List<Review> reviewsOf(int id) const
    {
        return reviews[id]->toList();
    }

    double userRating(int id) const                      // average of the stars: walks the list (0 = no reviews yet)
    {
        return reviews[id]->average();
    }

    void loadReviews()                                   // reviews.txt -> the linked lists
    {
        ifstream fin(REVIEW_FILE);
        string line;
        while (getline(fin, line))
        {
            List<string> f = split(line, '|');
            if (f.size() < 3)
            {
                continue;
            }
            int id = find(f[0]);
            if (id >= 0)
            {
                reviews[id]->addLast({ atoi(f[1].c_str()), f[2] });
            }
        }
    }
};

#endif
