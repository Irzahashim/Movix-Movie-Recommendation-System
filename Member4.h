// ===========================================================================
//  Member4.h  --  MEMBER 4:  STACK  +  LINKED LIST (REVIEWS)  +  DECISION TREE
// ===========================================================================
//  What is in this file
//    1. Stack        : LIFO stack of ints (linked nodes, push / pop at the top)
//    2. ReviewList   : singly linked list of the reviews of ONE movie (+ average stars)
//    3. DecisionTree : yes / no questions that lead down to a genre (a leaf)
//
//  Where the project uses them (see Engine.h, the part marked MEMBER 4)
//    - Back / Forward buttons : two Stacks of movie ids (history, forward)
//    - Recent movies (chips)  : read from the history Stack
//    - Reviews page           : one ReviewList per movie, average stars
//    - "Help me choose"       : DecisionTree + a Stack of the answers (Undo = pop)
//
//  Notes
//    - Needs List<T> (our vector replacement). It is defined in Engine.h BEFORE this
//      file is included, so do not compile this file alone.
// ===========================================================================
#ifndef MEMBER4_H
#define MEMBER4_H

// ---------------------------------------------------------------------------
// 1. STACK of ints  (LIFO: the last item pushed is the first one popped)
// ---------------------------------------------------------------------------
struct StackNode
{
    int data;
    StackNode* next;                                     // the node below this one

    StackNode(int d)
    {
        data = d;
        next = nullptr;
    }
};

class Stack
{
    StackNode* top;                                      // the newest item
    int count;

public:
    Stack();
    Stack(const Stack&) = delete;                        // a stack owns its nodes, so it cannot be copied
    Stack& operator=(const Stack&) = delete;
    ~Stack();
    void push(int v);                                    // put v on top
    void pop();                                          // remove the top item (stack must not be empty)
    int peek() const;                                    // look at the top without removing it
    void clear();
    int size() const;
    bool empty() const;
    List<int> topFirst() const;                          // copy of the items, top first
};

inline Stack::Stack()
{
    top = nullptr;
    count = 0;
}

inline Stack::~Stack()
{
    clear();
}

inline void Stack::push(int v)
{
    StackNode* n = new StackNode(v);
    n->next = top;                                       // the new node sits on the old top
    top = n;
    count++;
}

inline void Stack::pop()
{
    StackNode* n = top;
    top = n->next;
    delete n;
    count--;
}

inline int Stack::peek() const
{
    return top->data;
}

inline void Stack::clear()
{
    while (top != nullptr)
    {
        pop();
    }
}

inline int Stack::size() const
{
    return count;
}

inline bool Stack::empty() const
{
    return count == 0;
}

inline List<int> Stack::topFirst() const
{
    List<int> out;
    StackNode* cur = top;
    while (cur != nullptr)                               // walk from the top to the bottom
    {
        out.push_back(cur->data);
        cur = cur->next;
    }
    return out;
}

// ---------------------------------------------------------------------------
// 2. REVIEW LIST  (singly linked list: the newest review is added at the end)
// ---------------------------------------------------------------------------
struct Review
{
    int stars;                                           // 1 to 5
    string text;
};

struct ReviewNode
{
    Review data;
    ReviewNode* next;

    ReviewNode(const Review& r)
    {
        data = r;
        next = nullptr;
    }
};

class ReviewList
{
    ReviewNode* head;
    ReviewNode* tail;
    int count;

public:
    ReviewList();
    ReviewList(const ReviewList&) = delete;
    ReviewList& operator=(const ReviewList&) = delete;
    ~ReviewList();
    void addLast(const Review& r);                       // insert at the end
    int size() const;
    double average() const;                              // average stars, walks the list (0 = no reviews yet)
    List<Review> toList() const;                         // copy of all the reviews, oldest first
};

inline ReviewList::ReviewList()
{
    head = nullptr;
    tail = nullptr;
    count = 0;
}

inline ReviewList::~ReviewList()
{
    while (head != nullptr)
    {
        ReviewNode* n = head;
        head = n->next;
        delete n;
    }
}

inline void ReviewList::addLast(const Review& r)
{
    ReviewNode* n = new ReviewNode(r);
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

inline int ReviewList::size() const
{
    return count;
}

inline double ReviewList::average() const
{
    if (count == 0)
    {
        return 0;
    }
    int sum = 0;
    ReviewNode* cur = head;
    while (cur != nullptr)
    {
        sum += cur->data.stars;
        cur = cur->next;
    }
    return (double)sum / count;
}

inline List<Review> ReviewList::toList() const
{
    List<Review> out;
    ReviewNode* cur = head;
    while (cur != nullptr)
    {
        out.push_back(cur->data);
        cur = cur->next;
    }
    return out;
}

// ---------------------------------------------------------------------------
// 3. DECISION TREE  (every inner node asks a yes/no question, every leaf is a genre)
//    The Stack remembers the answers given so far (1 = Yes, 0 = No).
//    The question on screen is found by walking down from the root along those answers.
//    Undo = pop the last answer.
// ---------------------------------------------------------------------------
struct Decision
{
    string text;                                         // the question (inner node) or the genre (leaf)
    Decision* yes;                                       // next node if the answer is Yes
    Decision* no;                                        // next node if the answer is No   (leaf: both are nullptr)

    Decision(const string& t, Decision* y = nullptr, Decision* n = nullptr)
    {
        text = t;
        yes = y;
        no = n;
    }
};

class DecisionTree
{
    Decision* root;
    Stack answers;                                       // 1 = Yes, 0 = No (top = the last answer)
    static void destroy(Decision* n);

public:
    DecisionTree();                                      // builds the questions and the genre leaves
    DecisionTree(const DecisionTree&) = delete;
    DecisionTree& operator=(const DecisionTree&) = delete;
    ~DecisionTree();
    Decision* current() const;                           // the question (or genre leaf) on screen
    void answer(bool yes);                               // go down the Yes branch or the No branch
    void undo();                                         // go back up one question
    void restart();                                      // start again from the root
    int depth() const;                                   // how many answers were given
    string path() const;                                 // "Yes  >  No  >  Yes"
};

inline DecisionTree::DecisionTree()                      // built from the bottom (leaves) up to the root question
{
    Decision* animation = new Decision("Animation");
    Decision* comedy = new Decision("Comedy");
    Decision* romance = new Decision("Romance");
    Decision* scifi = new Decision("Sci-Fi");
    Decision* fantasy = new Decision("Fantasy");
    Decision* crime = new Decision("Crime");
    Decision* action = new Decision("Action");
    Decision* horror = new Decision("Horror");
    Decision* biography = new Decision("Biography");
    Decision* drama = new Decision("Drama");

    Decision* qLaugh = new Decision("Do you want to laugh a lot?", comedy, romance);
    Decision* qCartoons = new Decision("Do you like cartoons?", animation, qLaugh);
    Decision* qSpace = new Decision("Do you like space and technology?", scifi, fantasy);
    Decision* qCrime = new Decision("Do you like crime and tension?", crime, action);
    Decision* qFuture = new Decision("Is it set in the future or in a fantasy world?", qSpace, qCrime);
    Decision* qTrue = new Decision("Do you want a true story?", biography, drama);
    Decision* qScary = new Decision("Do you want something scary?", horror, qTrue);
    Decision* qAction = new Decision("Do you want action and excitement?", qFuture, qScary);
    root = new Decision("Do you want something light and fun?", qCartoons, qAction);
}

inline DecisionTree::~DecisionTree()
{
    destroy(root);
}

inline void DecisionTree::destroy(Decision* n)           // postorder delete
{
    if (n == nullptr)
    {
        return;
    }
    destroy(n->yes);
    destroy(n->no);
    delete n;
}

inline Decision* DecisionTree::current() const
{
    Decision* cur = root;
    List<int> a = answers.topFirst();
    for (int i = (int)a.size() - 1; i >= 0; i--)         // oldest answer first
    {
        cur = (a[i] == 1) ? cur->yes : cur->no;
    }
    return cur;
}

inline void DecisionTree::answer(bool yes)
{
    if (current()->yes != nullptr)                       // only a question can be answered, not a leaf
    {
        answers.push(yes ? 1 : 0);
    }
}

inline void DecisionTree::undo()
{
    if (!answers.empty())
    {
        answers.pop();
    }
}

inline void DecisionTree::restart()
{
    answers.clear();
}

inline int DecisionTree::depth() const
{
    return answers.size();
}

inline string DecisionTree::path() const
{
    string s;
    List<int> a = answers.topFirst();
    for (int i = (int)a.size() - 1; i >= 0; i--)
    {
        if (!s.empty())
        {
            s += "  >  ";
        }
        s += (a[i] == 1) ? "Yes" : "No";
    }
    return s;
}

#endif
