#ifndef GAME_FLOWSERVER_H
#define GAME_FLOWSERVER_H

class FlowServer;

// Interface of the objects registered with a FlowServer (the game's screens / flow states).
// Only the slots FlowServer calls are named.
class FlowClient {
public:
    virtual ~FlowClient();
    virtual void OnUpdate(FlowServer* server, int id, int x, int y, unsigned int mask, int userData);   // 0xc
    virtual void OnUpdate2(FlowServer* server, int id, int x, int y, unsigned int a, unsigned int b,
                           int userData);                                                          // 0x10
    virtual void OnInput3(FlowServer* server, int id, int x, int y, int userData);                // 0x14
    virtual int OnInput4(FlowServer* server, int id, int x, int y, int userData);                 // 0x18
    virtual void OnInput1(FlowServer* server, int id, int x, int y, int userData);                // 0x1c
};

// Payload of the EventManager events 3 (entered a client) and 4 (left a client).
struct FlowEvent {
    FlowEvent(int x_, int y_, int ev_, void* node_, bool handled_ = false)
        : x(x_), y(y_), ev(ev_), node(node_), handled(handled_) {}
    int x;          // 0x0
    int y;          // 0x4
    int ev;         // 0x8
    void* node;     // 0xc
    bool handled;   // 0x10
};

// Dispatches input/update calls to registered clients in priority order (16 priority lists plus
// one extra list for clients registered with mask 0).
// size 0x94
class FlowServer {
public:
    struct Node {
        FlowClient* client;  // 0x0
        unsigned int id;     // 0x4
        unsigned int mask;   // 0x8
        int userData;        // 0xc
        Node* next;          // 0x10
#ifdef PORT
        FlowClient* registered; // the pointer Add was given (client is its real Task base)
#endif
    };

    FlowServer();
    virtual ~FlowServer();
    bool Add(FlowClient* client, int priority, unsigned int mask, int userData, int* outId);
    bool Remove(unsigned int id);
    FlowClient* Find(unsigned int id);
    void Update(unsigned int mask, int x, int y);
    void Update2(unsigned int a, unsigned int b, int x, int y);
    int HandleInput(int ev, int x, int y);
    void Broadcast(unsigned int x, int y);
    void DeleteList(Node* node);

    Node* m_heads[16];  // 0x4
    Node* m_tails[16];  // 0x44
    Node* m_extraHead;  // 0x84
    Node* m_extraTail;  // 0x88
    int m_curPriority;  // 0x8c
    Node* m_cur;        // 0x90

    static int s_nextId;
};

int FlowServer_MapButton(unsigned int button);

#endif
