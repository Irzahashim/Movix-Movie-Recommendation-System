// ===========================================================================
//  Member2.h  --  MEMBER 2:  BINARY SEARCH TREE (BST)  +  QUEUE
// ===========================================================================
//  What is in this file
//    1. Queue : FIFO line (front / back pointers). It is the only <T> class in the
//               project, because we need it for ints, strings and tree nodes.
//    2. BST   : binary search tree on title keys
//               - iterative insert and iterative search (Lecture 20)
//               - preorder / inorder / postorder (recursive) + level order (Queue) (Lecture 19)
//               - findMin / findMax, height, prefix search (autocomplete)
//
//  Where the project uses them (see Engine.h, the part marked MEMBER 2)
//    - titleIndex  : BST   "inception" -> movie id    (search, autocomplete, A-Z page)
//    - Watch next  : Queue of movie ids
//    - Loading     : Queue of the lines of movies.txt
//    - Developer tab : the 4 traversal buttons, smallest / largest title
//
//  Notes
//    - Needs List<T> (our vector replacement). It is defined in Engine.h BEFORE this
//      file is included, so do not compile this file alone.
//    - Only plain BST here. The self-balancing AVL tree is in Member1.h.
// ===========================================================================
#ifndef MEMBER2_H
#define MEMBER2_H

// ---------------------------------------------------------------------------
// 1. QUEUE  (FIFO: the first item that joined is the first one to leave)
// ---------------------------------------------------------------------------
template <typename T>
struct QueueNode
{
    T data;
    QueueNode* next;

    QueueNode(const T& d)
    {
        data = d;
        next = nullptr;
    }
};

template <typename T>
class Queue
{
    QueueNode<T>* front;                                 // next one to leave
    QueueNode<T>* back;                                  // last one that joined
    int count;

public:
    Queue();
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;
    ~Queue();
    void enqueue(const T& v);                            // join the back of the line
    T dequeue();                                         // leave from the front (queue must not be empty)
    bool contains(const T& v) const;
    bool remove(const T& v);                             // remove from the middle of the line
    bool empty() const;
    int size() const;
    List<T> items() const;                               // front ... back
};

template <typename T>
Queue<T>::Queue()
{
    front = nullptr;
    back = nullptr;
    count = 0;
}

template <typename T>
Queue<T>::~Queue()
{
    while (front != nullptr)
    {
        dequeue();
    }
}

template <typename T>
void Queue<T>::enqueue(const T& v)
{
    QueueNode<T>* n = new QueueNode<T>(v);
    if (back == nullptr)                                 // empty queue: the new node is front and back
    {
        front = n;
    }
    else
    {
        back->next = n;
    }
    back = n;
    count++;
}

template <typename T>
T Queue<T>::dequeue()
{
    QueueNode<T>* n = front;
    T d = n->data;
    front = n->next;
    if (front == nullptr)                                // the queue became empty
    {
        back = nullptr;
    }
    delete n;
    count--;
    return d;
}

template <typename T>
bool Queue<T>::contains(const T& v) const
{
    QueueNode<T>* cur = front;
    while (cur != nullptr)
    {
        if (cur->data == v)
        {
            return true;
        }
        cur = cur->next;
    }
    return false;
}

template <typename T>
bool Queue<T>::remove(const T& v)                        // works for the front, the middle and the back
{
    QueueNode<T>* prev = nullptr;
    QueueNode<T>* cur = front;
    while (cur != nullptr)
    {
        if (cur->data == v)
        {
            if (prev == nullptr)                         // deleting the front
            {
                front = cur->next;
            }
            else
            {
                prev->next = cur->next;                  // skip over the deleted node
            }
            if (cur == back)                             // deleting the back
            {
                back = prev;
            }
            delete cur;
            count--;
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    return false;
}

template <typename T>
bool Queue<T>::empty() const
{
    return count == 0;
}

template <typename T>
int Queue<T>::size() const
{
    return count;
}

template <typename T>
List<T> Queue<T>::items() const
{
    List<T> out;
    QueueNode<T>* cur = front;
    while (cur != nullptr)
    {
        out.push_back(cur->data);
        cur = cur->next;
    }
    return out;
}

// ---------------------------------------------------------------------------
// 2. BINARY SEARCH TREE on string keys  (smaller keys go left, bigger keys go right)
//    No balancing here: sorted input turns this tree into a chain (see AVL in Member1.h).
// ---------------------------------------------------------------------------
struct BSTNode
{
    string key;                                          // lower-case title
    int value;                                           // movie id
    BSTNode* left;
    BSTNode* right;

    BSTNode(const string& k, int v)
    {
        key = k;
        value = v;
        left = nullptr;
        right = nullptr;
    }
};

class BST
{
    BSTNode* root;

public:
    int count;                                           // number of nodes

    BST();
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;
    ~BST();
    bool insert(const string& key, int value);           // iterative insert, false if the key already exists
    BSTNode* search(const string& key) const;            // iterative search, nullptr if not found
    int height() const;                                  // number of levels (empty tree = 0)
    List<BSTNode*> inorder() const;                      // left, root, right  = alphabetical order
    List<BSTNode*> preorder() const;                     // root, left, right
    List<BSTNode*> postorder() const;                    // left, right, root
    List<BSTNode*> levelorder() const;                   // level by level (uses our Queue)
    BSTNode* findMin() const;                            // follow the left pointers
    BSTNode* findMax() const;                            // follow the right pointers
    List<BSTNode*> prefixSearch(const string& p, int limit) const;   // keys that start with p

private:
    static int heightOf(BSTNode* n);
    static void destroy(BSTNode* n);
    static void inorderRec(BSTNode* n, List<BSTNode*>& out);
    static void preRec(BSTNode* n, List<BSTNode*>& out);
    static void postRec(BSTNode* n, List<BSTNode*>& out);
    static void prefixRec(BSTNode* n, const string& p, int limit, List<BSTNode*>& out);
};

inline BST::BST()
{
    root = nullptr;
    count = 0;
}

inline BST::~BST()
{
    destroy(root);
}

inline bool BST::insert(const string& key, int value)    // Lecture 20: iterative insertion with cur and parent
{
    BSTNode* fresh = new BSTNode(key, value);
    if (root == nullptr)                                 // empty tree: the new node is the root
    {
        root = fresh;
        count++;
        return true;
    }

    BSTNode* cur = root;
    BSTNode* parent = nullptr;
    while (cur != nullptr)
    {
        parent = cur;
        if (key < cur->key)
        {
            cur = cur->left;
        }
        else if (key > cur->key)
        {
            cur = cur->right;
        }
        else                                             // duplicate key
        {
            delete fresh;
            return false;
        }
    }
    if (key < parent->key)                               // cur is nullptr: parent gets the new node
    {
        parent->left = fresh;
    }
    else
    {
        parent->right = fresh;
    }
    count++;
    return true;
}

inline BSTNode* BST::search(const string& key) const     // Lecture 20: iterative search
{
    BSTNode* cur = root;
    while (cur != nullptr)
    {
        if (key == cur->key)
        {
            return cur;
        }
        if (key < cur->key)
        {
            cur = cur->left;
        }
        else
        {
            cur = cur->right;
        }
    }
    return nullptr;
}

inline int BST::height() const
{
    return heightOf(root);
}

inline List<BSTNode*> BST::inorder() const
{
    List<BSTNode*> out;
    inorderRec(root, out);
    return out;
}

inline List<BSTNode*> BST::preorder() const
{
    List<BSTNode*> out;
    preRec(root, out);
    return out;
}

inline List<BSTNode*> BST::postorder() const
{
    List<BSTNode*> out;
    postRec(root, out);
    return out;
}

inline List<BSTNode*> BST::levelorder() const            // Lecture 19: level-order with a queue
{
    List<BSTNode*> out;
    if (root == nullptr)
    {
        return out;
    }

    Queue<BSTNode*> q;
    q.enqueue(root);
    while (!q.empty())
    {
        BSTNode* cur = q.dequeue();                      // take the first node in line ...
        out.push_back(cur);
        if (cur->left != nullptr)                        // ... and put its children at the back (left first)
        {
            q.enqueue(cur->left);
        }
        if (cur->right != nullptr)
        {
            q.enqueue(cur->right);
        }
    }
    return out;
}

inline BSTNode* BST::findMin() const                     // Lecture 20: the smallest key is the leftmost node
{
    if (root == nullptr)
    {
        return nullptr;
    }
    BSTNode* cur = root;
    while (cur->left != nullptr)
    {
        cur = cur->left;
    }
    return cur;
}

inline BSTNode* BST::findMax() const                     // the biggest key is the rightmost node
{
    if (root == nullptr)
    {
        return nullptr;
    }
    BSTNode* cur = root;
    while (cur->right != nullptr)
    {
        cur = cur->right;
    }
    return cur;
}

inline List<BSTNode*> BST::prefixSearch(const string& p, int limit) const
{
    List<BSTNode*> out;
    prefixRec(root, p, limit, out);
    return out;
}

inline int BST::heightOf(BSTNode* n)
{
    if (n == nullptr)
    {
        return 0;
    }
    return 1 + max(heightOf(n->left), heightOf(n->right));
}

inline void BST::destroy(BSTNode* n)                     // postorder delete: kids first, then the node
{
    if (n == nullptr)
    {
        return;
    }
    destroy(n->left);
    destroy(n->right);
    delete n;
}

inline void BST::inorderRec(BSTNode* n, List<BSTNode*>& out)      // Lecture 19: L - N - R
{
    if (n == nullptr)
    {
        return;
    }
    inorderRec(n->left, out);
    out.push_back(n);
    inorderRec(n->right, out);
}

inline void BST::preRec(BSTNode* n, List<BSTNode*>& out)          // Lecture 19: N - L - R
{
    if (n == nullptr)
    {
        return;
    }
    out.push_back(n);
    preRec(n->left, out);
    preRec(n->right, out);
}

inline void BST::postRec(BSTNode* n, List<BSTNode*>& out)         // Lecture 19: L - R - N
{
    if (n == nullptr)
    {
        return;
    }
    postRec(n->left, out);
    postRec(n->right, out);
    out.push_back(n);
}

inline void BST::prefixRec(BSTNode* n, const string& p, int limit, List<BSTNode*>& out)   // skips subtrees that cannot match
{
    if (n == nullptr || (int)out.size() >= limit)
    {
        return;
    }
    if (n->key > p)                                      // keys in the left subtree can still start with p
    {
        prefixRec(n->left, p, limit, out);
    }
    if ((int)out.size() < limit && n->key.compare(0, p.size(), p) == 0)
    {
        out.push_back(n);
    }
    if (n->key.substr(0, p.size()) <= p)                 // keys in the right subtree can still start with p
    {
        prefixRec(n->right, p, limit, out);
    }
}

#endif
