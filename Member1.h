// ===========================================================================
//  Member1.h  --  MEMBER 1:  LINKED LIST  +  AVL TREE
// ===========================================================================
//  What is in this file
//    1. LinkedList : singly linked list of movie ids (one list per genre / per actor)
//    2. GenreEntry : the value stored in the AVL tree (a name + its LinkedList)
//    3. AVLTree    : self-balancing BST (height + balance factor + 4 rotations)
//
//  Where the project uses them (see Engine.h, the part marked MEMBER 1)
//    - Genre index : AVLTree  "drama"  -> LinkedList of all drama movie ids
//    - Cast index  : AVLTree  "tom hanks" -> LinkedList of his movie ids
//    - Developer tab : "Run sorted-insert test" compares BST height with AVL height
//
//  Notes
//    - Needs List<T> (our vector replacement). It is defined in Engine.h BEFORE this
//      file is included, so do not compile this file alone.
//    - The AVL code follows Lecture 22 (AVL Trees): height(nullptr) = -1, leaf = 0,
//      balance factor = height(left) - height(right), recursive insert + rebalance().
// ===========================================================================
#ifndef MEMBER1_H
#define MEMBER1_H

// ---------------------------------------------------------------------------
// 1. SINGLY LINKED LIST of ints  (head + tail pointer, so adding at the end is O(1))
// ---------------------------------------------------------------------------
struct ListNode
{
    int data;                                            // a movie id
    ListNode* next;

    ListNode(int d)
    {
        data = d;
        next = nullptr;
    }
};

class LinkedList
{
    ListNode* head;
    ListNode* tail;
    int count;

public:
    LinkedList();
    LinkedList(const LinkedList&) = delete;              // a list owns its nodes, so it cannot be copied
    LinkedList& operator=(const LinkedList&) = delete;
    ~LinkedList();
    void addLast(int d);                                 // insert at the end
    int removeFirst();                                   // delete the first node (list must not be empty)
    bool remove(int d);                                  // delete the first node holding d
    bool contains(int d) const;                          // search the list
    int size() const;
    List<int> toList() const;                            // copy of all the ids, head to tail
};

inline LinkedList::LinkedList()
{
    head = nullptr;
    tail = nullptr;
    count = 0;
}

inline LinkedList::~LinkedList()
{
    while (head != nullptr)
    {
        removeFirst();
    }
}

inline void LinkedList::addLast(int d)
{
    ListNode* n = new ListNode(d);
    if (tail == nullptr)                                 // empty list: the new node is head and tail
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

inline int LinkedList::removeFirst()
{
    ListNode* n = head;
    int d = n->data;
    head = n->next;
    if (head == nullptr)                                 // the list became empty
    {
        tail = nullptr;
    }
    delete n;
    count--;
    return d;
}

inline bool LinkedList::remove(int d)                    // works for the head, the middle and the tail
{
    ListNode* prev = nullptr;
    ListNode* cur = head;
    while (cur != nullptr)
    {
        if (cur->data == d)
        {
            if (prev == nullptr)                         // deleting the head
            {
                head = cur->next;
            }
            else
            {
                prev->next = cur->next;                  // skip over the deleted node
            }
            if (cur == tail)                             // deleting the tail
            {
                tail = prev;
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

inline bool LinkedList::contains(int d) const
{
    ListNode* cur = head;
    while (cur != nullptr)
    {
        if (cur->data == d)
        {
            return true;
        }
        cur = cur->next;
    }
    return false;
}

inline int LinkedList::size() const
{
    return count;
}

inline List<int> LinkedList::toList() const
{
    List<int> out;
    ListNode* cur = head;
    while (cur != nullptr)                               // walk from head to tail
    {
        out.push_back(cur->data);
        cur = cur->next;
    }
    return out;
}

// ---------------------------------------------------------------------------
// 2. GenreEntry: the value stored in the genre AVL tree and in the cast AVL tree
// ---------------------------------------------------------------------------
struct GenreEntry
{
    string name;                                         // "Drama" or "Tom Hanks" (original spelling)
    LinkedList movies;                                   // ids of the movies of this genre / actor
};

// ---------------------------------------------------------------------------
// 3. AVL TREE on string keys  (a BST that keeps itself balanced, Lecture 22)
//    AVL rule: for every node, height(left) - height(right) is -1, 0 or +1.
//    After an insert, every node on the way back up is checked and rotated if needed.
// ---------------------------------------------------------------------------
struct AVLNode
{
    string key;
    GenreEntry* value;
    AVLNode* left;
    AVLNode* right;
    int height;                                          // height(nullptr) = -1, height(leaf) = 0

    AVLNode(const string& k, GenreEntry* v)
    {
        key = k;
        value = v;
        left = nullptr;
        right = nullptr;
        height = 0;                                      // a new node is a leaf
    }
};

class AVLTree
{
    AVLNode* root;

public:
    int count;                                           // number of nodes
    int rotations;                                       // how many rotations were needed so far

    AVLTree();
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;
    ~AVLTree();
    void insert(const string& key, GenreEntry* value);   // BST insert + rebalance (duplicates are ignored)
    AVLNode* search(const string& key) const;            // iterative search, nullptr if not found
    int height() const;                                  // number of levels (empty tree = 0, like the BST)
    List<AVLNode*> inorder() const;                      // left, root, right = alphabetical order

private:
    static int height(AVLNode* n);                       // slides: null = -1
    static int balanceFactor(AVLNode* n);                // height(left) - height(right)
    static void updateHeight(AVLNode* n);
    AVLNode* rotateRight(AVLNode* y);                    // fixes the LL case
    AVLNode* rotateLeft(AVLNode* x);                     // fixes the RR case
    AVLNode* rebalance(AVLNode* n);                      // chooses LL, RR, LR or RL
    AVLNode* insertNode(AVLNode* node, const string& key, GenreEntry* value);
    static void destroy(AVLNode* n);
    static void inorderRec(AVLNode* n, List<AVLNode*>& out);
};

inline AVLTree::AVLTree()
{
    root = nullptr;
    count = 0;
    rotations = 0;
}

inline AVLTree::~AVLTree()
{
    destroy(root);
}

inline int AVLTree::height(AVLNode* n)
{
    return n ? n->height : -1;
}

inline int AVLTree::balanceFactor(AVLNode* n)
{
    if (!n)
    {
        return 0;
    }
    return height(n->left) - height(n->right);
}

inline void AVLTree::updateHeight(AVLNode* n)
{
    n->height = 1 + max(height(n->left), height(n->right));
}

inline AVLNode* AVLTree::rotateRight(AVLNode* y)
{
    AVLNode* x = y->left;
    AVLNode* T2 = x->right;

    x->right = y;
    y->left = T2;

    updateHeight(y);                                     // lower node first
    updateHeight(x);                                     // new root second
    rotations++;
    return x;
}

inline AVLNode* AVLTree::rotateLeft(AVLNode* x)
{
    AVLNode* y = x->right;
    AVLNode* T2 = y->left;

    y->left = x;
    x->right = T2;

    updateHeight(x);                                     // lower node first
    updateHeight(y);                                     // new root second
    rotations++;
    return y;
}

inline AVLNode* AVLTree::rebalance(AVLNode* n)
{
    if (!n)
    {
        return n;
    }
    updateHeight(n);
    int bf = balanceFactor(n);

    if (bf > 1)                                          // left heavy
    {
        if (balanceFactor(n->left) < 0)
        {
            n->left = rotateLeft(n->left);               // LR case
        }
        return rotateRight(n);                           // LL or LR
    }
    if (bf < -1)                                         // right heavy
    {
        if (balanceFactor(n->right) > 0)
        {
            n->right = rotateRight(n->right);            // RL case
        }
        return rotateLeft(n);                            // RR or RL
    }
    return n;
}

inline AVLNode* AVLTree::insertNode(AVLNode* node, const string& key, GenreEntry* value)
{
    if (!node)
    {
        count++;
        return new AVLNode(key, value);
    }

    if (key < node->key)
    {
        node->left = insertNode(node->left, key, value);
    }
    else if (key > node->key)
    {
        node->right = insertNode(node->right, key, value);
    }
    else
    {
        return node;                                     // ignore duplicate keys
    }

    return rebalance(node);                              // update height and rotate if needed
}

inline void AVLTree::insert(const string& key, GenreEntry* value)
{
    root = insertNode(root, key, value);
}

inline AVLNode* AVLTree::search(const string& key) const   // same loop as the BST search (Lecture 20)
{
    AVLNode* cur = root;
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

inline int AVLTree::height() const
{
    return height(root) + 1;                             // +1 turns "edges" into "levels"
}

inline List<AVLNode*> AVLTree::inorder() const
{
    List<AVLNode*> out;
    inorderRec(root, out);
    return out;
}

inline void AVLTree::destroy(AVLNode* n)                 // postorder delete: kids first, then the node
{
    if (n == nullptr)
    {
        return;
    }
    destroy(n->left);
    destroy(n->right);
    delete n;
}

inline void AVLTree::inorderRec(AVLNode* n, List<AVLNode*>& out)
{
    if (n == nullptr)
    {
        return;
    }
    inorderRec(n->left, out);
    out.push_back(n);
    inorderRec(n->right, out);
}

#endif
