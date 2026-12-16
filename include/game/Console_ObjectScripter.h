#ifndef GAME_CONSOLE_OBJECTSCRIPTER_H
#define GAME_CONSOLE_OBJECTSCRIPTER_H

// Console::ObjectScripter TU: .text 0x8011FC64-0x8012167C, .data 0x8024B7B8-0x8024B990,
// .sdata 0x802A4DD0-0x802A4E08, .bss 0x8029AA60 (0x900), .sbss 0x802A9820-0x802A9838.
// The builtin type registration (0x8012167C-0x80122020) is a second TU, see
// src/game/Console_ObjectScripterTypes.cpp.

namespace Console {

class Class;
class Object;
class tFunction;
class ScriptValue; // the values of ObjectScripter::m_unk08 (dtor 0x8011F660)

// String-keyed table of pointers (ELF hash, linear scan). Also used by Console::Class for its
// methods (fn_8011F438 / fn_8011F53C / fn_8011F568).
struct HashEntry {
    ~HashEntry() { delete[] m_name; }

    char* m_name;       // 0x00
    unsigned int m_hash; // 0x04
    int m_collisions;   // 0x08 other entries with the same hash
    int m_unk0C;        // 0x0C
    void* m_value;      // 0x10
};

class HashTable {
public:
    HashTable(unsigned int capacity);
    ~HashTable();
    void* Add(const char* name, void* value);
    void* Find(const char* name);
    int GetCount();
    const char* GetName(int index);
    HashEntry* FindEntry(const char* name);
    void* GetValue(unsigned int index);

    HashEntry** m_entries;   // 0x00
    unsigned int m_count;    // 0x04
    unsigned int m_capacity; // 0x08
};

// A HashTable that owns its values: deleting it deletes every value (DestroyValue overloads).
template <class T>
class OwningHashTable : public HashTable {
public:
    OwningHashTable(unsigned int capacity) : HashTable(capacity) {}
    T* Get(const char* name) { return (T*)Find(name); }
    void Put(const char* name, T* value) { Add(name, value); }
    ~OwningHashTable() {
        for (unsigned int i = 0; i < m_count; i++) {
            DestroyValue((T*)GetValue(i));
        }
    }
};

// Splits a command line on a separator character; "quoted strings" are single tokens.
class Tokenizer {
public:
    Tokenizer();
    ~Tokenizer();
    void Tokenize(const char* string);
    const char* Get(unsigned int index) { return index < m_count ? m_tokens[index] : ""; }

    char m_separator;      // 0x000
    int m_count;           // 0x004
    char* m_tokens[32];    // 0x008
    int m_quoted[32];      // 0x088
    char m_buffer[0x400];  // 0x108
};

// The output sink: slot 0xC prints a line.
class Output {
public:
    virtual void vf08() = 0;
    virtual void Print(const char* text) = 0; // 0x0C
};

class Interpreter {
public:
    virtual ~Interpreter() {}
    virtual void Execute(const char* line) = 0;               // 0x0C
    virtual char* Complete(const char* line) = 0;             // 0x10
    virtual char* NextCompletion() = 0;                       // 0x14
};

// vtable 0x8024B960, size 0x150
class ObjectScripter : public Interpreter {
public:
    ObjectScripter();
    virtual ~ObjectScripter();
    void AddClass(Class* cls);
    void AddVariable(const char* className, const char* name, void* data);
    void Print(const char* text);
    void Use(const char* name);
    void ExecuteCommand(const char* command);
    void ExecuteFile(const char* fileName);
    virtual void Execute(const char* line);
    void AddFunction(const char* name, void* function, const char* signature, void* data, int ownsData);
    virtual char* Complete(const char* line);
    virtual char* NextCompletion();

    OwningHashTable<Class>* m_classes;      // 0x04
    OwningHashTable<ScriptValue>* m_unk08;  // 0x08
    OwningHashTable<Object>* m_variables;   // 0x0C
    Class* m_rootClass;      // 0x10 "ObjectScripter"
    Object* m_self;          // 0x14 "scripter"
    Object* m_current;       // 0x18 set by "use"
    int m_completeMode;      // 0x1C 1 argument, 2 method, 3 variable/function
    int m_completeIndex;     // 0x20
    Object* m_completeObject; // 0x24
    char m_completePrefix[256]; // 0x28
    char m_completeWord[32]; // 0x128
    Output* m_output;        // 0x148
    bool m_quiet;            // 0x14C
};

} // namespace Console

#endif
