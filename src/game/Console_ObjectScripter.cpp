// UNIT-NOTE: the real Console::ObjectScripter TU is .text 0x8011FC64-0x8012167C (.data
// 0x8024B7B8-0x8024B990, .sdata 0x802A4DD0-0x802A4E08, .bss 0x8029AA60-0x8029B360, .sbss
// 0x802A9820-0x802A9838). Its first functions (the static "use" callback 0x8011FC64, the
// constructor 0x8011FC90 and the weak ~Interpreter 0x8011FE38) sit in the provisional
// game/Console_Method.cpp range. Evidence: Method/Closure/tFunction's RTTI names and vtables
// (0x8024B738-0x8024B7B8) precede this TU's strings, and this TU's .data ends with its own
// RTTI names + vtables. 0x8012167C-0x80122020 is a second TU (builtin types; it re-pools "s",
// "print", "set", "as_int" and "" in its own .sdata 0x802A4E08-0x802A4E64), unit
// game/Console_ObjectScripterTypes.cpp. 0x80122020 onward is the physics library (GC/1.2.5n).
// The TU is built optimised for size (stmw/lmw for 2+ saved registers), with no fused
// multiply-add.
#pragma optimize_for_size on

#include "game/Console_ObjectScripter.h"

// TODO(header): MSL C
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" char* strcpy(char* dst, const char* src);
extern "C" char* strcat(char* dst, const char* src);
extern "C" int strcmp(const char* a, const char* b);
extern "C" unsigned long strlen(const char* s);
extern "C" void* memset(void* dst, int c, unsigned long n);
extern "C" void* memcpy(void* dst, const void* src, unsigned long n);
extern "C" int atoi(const char* s);
extern "C" double fn_80100F8C(const char* s); // atof
// end TODO(header)

#include "game/Console_ObjectScripterTodo.h"

void* operator new(unsigned long size);
void* operator new[](unsigned long size);
void operator delete(void* p);
void operator delete[](void* p);

namespace Console {
void RegisterTypes(ObjectScripter* scripter); // 0x801219D0, builtin types TU
}

using namespace Console;

// @data 0x802A9830 sConsolePool
// @data 0x802A9834 sConsoleRefCount
Pool* sConsolePool;
int sConsoleRefCount;

// Line reader over a whole file read into memory.
class FileReader {
public:
    FileReader(const char* fileName);
    ~FileReader();
    bool IsOpen();
    bool IsEOF();
    void ReadLine(char* buffer, int size);

    IRadFile* m_file;    // 0x00
    char* m_data;        // 0x04
    unsigned int m_size; // 0x08
    unsigned int m_pos;  // 0x0C
};

static char sStrings[9][256];

// 0x8011FC64
static void UseCallback(const char* name, ObjectScripter* scripter) {
    scripter->Use(name);
}

// 0x8011FC90
ObjectScripter::ObjectScripter() {
    if (sConsoleRefCount++ == 0) {
        Pool* pool = (Pool*)operator new(0x28);
        if (pool) {
            fn_801545B4(pool, 0x1000);
        }
        sConsolePool = pool;
    }
    m_classes = new OwningHashTable<Class>(0x100);
    m_unk08 = new OwningHashTable<ScriptValue>(0x100);
    m_variables = new OwningHashTable<Object>(0x400);
    Class* cls = new Class("ObjectScripter", 0, 0x100);
    m_rootClass = cls;
    Object* self = new Object(m_rootClass, this, false);
    m_self = self;
    m_classes->Add("ObjectScripter", m_rootClass);
    m_variables->Add("scripter", m_self);
    m_current = 0;
    AddFunction("use", (void*)UseCallback, "s", this, 0);
    RegisterTypes(this);
    m_completeMode = 0;
    m_completeObject = 0;
    m_output = 0;
    m_quiet = false;
}

// 0x8011FE84
ObjectScripter::~ObjectScripter() {
    delete m_variables;
    delete m_unk08;
    delete m_classes;
    if (--sConsoleRefCount == 0) {
        delete sConsolePool;
    }
}

// 0x8011FFFC
void ObjectScripter::AddClass(Class* cls) {
    m_classes->Put(cls->GetName(), cls);
}

// 0x80120028
void ObjectScripter::AddVariable(const char* className, const char* name, void* data) {
    Class* cls = m_classes->Get(className);
    if (m_variables->Get(name)) {
        char message[128];
        sprintf(message, "Variable \"%s\" already exists!", name);
        Print(message);
    } else {
        m_variables->Put(name, new Object(cls, data, false));
    }
}

// 0x801200D8
void ObjectScripter::Print(const char* text) {
    if (m_output) {
        m_output->Print(text);
    }
}

// 0x80120110
void ObjectScripter::Use(const char* name) {
    if (name == 0) {
        m_current = 0;
    } else {
        m_current = m_variables->Get(name);
    }
}

// 0x80120158
// NONMATCHING: register allocation (argIndex/name/obj/function get r30/r25/r29/r24, target r27/r29/r30/r28) and a few swapped arg setups; control flow, stack layout and calls match
void ObjectScripter::ExecuteCommand(const char* command) {
    static int sStringIndex;
    Tokenizer tokens;
    tokens.m_separator = ' ';
    tokens.Tokenize(command);
    int argIndex = 0;
    const char* name = tokens.Get(argIndex++);
    char result[256];
    void* args[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };
    Object* obj;
    if (m_current == 0) {
        obj = m_variables->Get(name);
        if (obj == 0) {
            obj = m_self;
        } else if (argIndex == tokens.m_count) {
            args[0] = result;
            void* data = obj->m_data;
            obj->m_class->FindMethod("print")->Call(1, args, data);
            Print(result);
            return;
        } else {
            name = tokens.Get(argIndex++);
        }
    } else {
        obj = m_current;
    }
    tFunction* function = obj->m_class->FindMethod(name);
    if (function == 0 && m_current != 0) {
        obj = m_variables->Get(name);
        if (obj == 0) {
            obj = m_self;
        } else {
            name = tokens.Get(argIndex++);
        }
        function = obj->m_class->FindMethod(name);
    }
    if (function == 0 && obj == m_self && !m_quiet) {
        char message[256];
        sprintf(message, "Unrecognized object or method '%s'", name);
        Print(message);
    }
    if (function == 0) {
        tFunction* set = obj->m_class->FindMethod("set");
        if (set == 0) {
            return;
        }
        args[0] = (void*)name;
        set->Call(1, args, obj->m_data);
        return;
    }
    if (fn_8011F858(function) != tokens.m_count - argIndex) {
        char message[256];
        sprintf(message, "Bad number of arguments for function \"%s\"", function->m_name);
        Print(message);
    }
    int i;
    for (i = 0; i < 8; i++) {
        const char* arg = tokens.Get(argIndex++);
        switch (fn_8011F860(function, i)) {
        case 's': {
            strcpy(sStrings[sStringIndex], arg);
            int index = sStringIndex;
            sStringIndex = (index + 1) % 8;
            args[i] = sStrings[index];
            break;
        }
        case 'i': {
            Object* var = m_variables->Get(arg);
            if (var) {
                tFunction* asInt = var->m_class->FindMethod("as_int");
                if (asInt) {
                    args[i] = (void*)asInt->Call(0, 0, var->m_data);
                } else {
                    args[i] = (void*)atoi(arg);
                }
            } else {
                args[i] = (void*)atoi(arg);
            }
            break;
        }
        case 'f': {
            float f = fn_80100F8C(arg);
            args[i] = *(void**)&f;
            break;
        }
        case 'c': {
            Object* var = m_variables->Get(arg);
            fn_8011F870(function, i, var->m_class->m_name);
            args[i] = var->m_data;
            break;
        }
        }
    }
    function->Call(i, args, obj->m_data);
}

// 0x801205E8
void ObjectScripter::ExecuteFile(const char* fileName) {
    FileReader file(fileName);
    if (!file.IsOpen()) {
        char message[256];
        sprintf(message, "Cannot execute config file (%s)", fileName);
        Print(message);
        return;
    }
    while (!file.IsEOF()) {
        char line[512];
        file.ReadLine(line, 512);
        if (line[0] != '#') {
            Execute(line);
        }
    }
}

// 0x801206C8
void ObjectScripter::Execute(const char* line) {
    Tokenizer commands;
    commands.m_separator = ';';
    commands.Tokenize(line);
    int count = commands.m_count; // unused; keeps the target's 4-byte slot below the Tokenizer
    for (int i = 0; i < commands.m_count; i++) {
        ExecuteCommand(commands.Get(i));
    }
}

// 0x80120760
void ObjectScripter::AddFunction(const char* name, void* function, const char* signature, void* data, int ownsData) {
    tFunction* f = new tFunction(name, function, signature, data, ownsData);
    m_rootClass->AddMethod(f);
}

// 0x801207D4
// NONMATCHING: the Tokenizer sits at sp+0x2C in the target (sp+0x30 here), same 4-byte inline slot as Execute
char* ObjectScripter::Complete(const char* line) {
    Tokenizer tokens;
    tokens.m_separator = ' ';
    tokens.Tokenize(line);
    const char* word;
    int argIndex = 0;
    word = tokens.Get(argIndex++);
    strcpy(m_completePrefix, "");
    m_completeMode = 0;
    m_completeIndex = 0;
    if (m_current) {
        m_completeObject = m_current;
    } else {
        m_completeObject = (Object*)m_variables->Find(word);
    }
    if (m_completeObject) {
        strcpy(m_completePrefix, word);
        strcat(m_completePrefix, " ");
        word = tokens.Get(argIndex++);
    }
    if (m_completeObject == 0 && tokens.m_count == 1) {
        m_completeMode = 3;
        strcpy(m_completeWord, word);
        strcpy(m_completePrefix, "");
        return NextCompletion();
    }
    if (m_completeObject == 0) {
        m_completeObject = m_self;
    }
    tFunction* function = m_completeObject->m_class->FindMethod(word);
    if (function == 0 && m_current != 0) {
        m_completeObject = m_self;
        function = m_completeObject->m_class->FindMethod(word);
    }
    if (function == 0) {
        m_completeMode = 2;
        strcpy(m_completeWord, word);
        return NextCompletion();
    }
    strcat(m_completePrefix, word);
    strcat(m_completePrefix, " ");
    word = tokens.Get(argIndex++);
    while (argIndex < tokens.m_count) {
        strcat(m_completePrefix, word);
        strcat(m_completePrefix, " ");
        word = tokens.Get(argIndex++);
    }
    strcpy(m_completeWord, word);
    m_completeMode = 1;
    return NextCompletion();
}

inline bool IsPrefix(const char* prefix, const char* string) {
    while (*prefix) {
        if (*prefix++ != *string++) {
            return false;
        }
    }
    return true;
}

// 0x80120A94
// NONMATCHING: target frame is 0x20 bigger (name[] at sp+0x30, not sp+0xC), registers differ, and the inlined prefix test compares the loaded byte with cmpwi where we emit clrlwi.; the calls match
char* ObjectScripter::NextCompletion() {
    char* result = sStrings[8];
    char name[64];
    strcpy(name, m_completeWord);
    int found = -1;
    switch (m_completeMode) {
    case 3: {
        int i;
        for (i = 0; i < m_variables->GetCount(); i++) {
            if (IsPrefix(m_completeWord, m_variables->GetName(i))) {
                found++;
            }
            if (found == m_completeIndex) {
                strcpy(name, m_variables->GetName(i));
                break;
            }
        }
        if (found != m_completeIndex) {
            HashTable* methods = m_rootClass->m_methods;
            for (i = 0; i < methods->GetCount(); i++) {
                if (IsPrefix(m_completeWord, methods->GetName(i))) {
                    found++;
                }
                if (found == m_completeIndex) {
                    strcpy(name, methods->GetName(i));
                    break;
                }
            }
        }
        if (found < m_completeIndex) {
            m_completeIndex = -1;
        }
        break;
    }
    case 1: {
        for (int i = 0; i < m_variables->GetCount(); i++) {
            if (IsPrefix(m_completeWord, m_variables->GetName(i))) {
                found++;
            }
            if (found == m_completeIndex) {
                strcpy(name, m_variables->GetName(i));
                break;
            }
        }
        if (found < m_completeIndex) {
            m_completeIndex = -1;
        }
        break;
    }
    case 2: {
        HashTable* methods = m_completeObject->m_class->m_methods;
        for (int i = 0; i < methods->GetCount(); i++) {
            if (IsPrefix(m_completeWord, methods->GetName(i))) {
                found++;
            }
            if (found == m_completeIndex) {
                strcpy(name, methods->GetName(i));
                break;
            }
        }
        if (found < m_completeIndex) {
            m_completeIndex = -1;
        }
        break;
    }
    }
    m_completeIndex++;
    strcpy(result, m_completePrefix);
    strcat(result, name);
    return result;
}

// 0x80120DF4
Tokenizer::Tokenizer() {
    m_separator = ' ';
    m_count = 0;
}

// 0x80120E08
Tokenizer::~Tokenizer() {}

// 0x80120E48
void Tokenizer::Tokenize(const char* string) {
    strcpy(m_buffer, string);
    char* p = m_buffer;
    while (*p == m_separator) {
        p++;
    }
    while (*p) {
        if (*p == '"') {
            p++;
            m_quoted[m_count] = 1;
            m_tokens[m_count++] = p;
            while (*p != '"' && *p) {
                p++;
            }
            if (*p == '"') {
                *p = 0;
                p++;
            }
        } else {
            m_quoted[m_count] = 0;
            m_tokens[m_count++] = p;
            static int inQuote = 0;
            inQuote = 0;
            while (*p) {
                if (*p == '"') {
                    inQuote = !inQuote;
                }
                if (*++p == m_separator && !inQuote) {
                    break;
                }
            }
        }
        if (*p == m_separator) {
            *p = 0;
            p++;
        }
        while (*p == m_separator) {
            p++;
        }
    }
}

// 0x80120FFC
FileReader::FileReader(const char* fileName) {
    m_file = 0;
    m_data = 0;
    m_size = 0;
    m_pos = 0;
    fn_801DA96C(&m_file, fileName, 0, 0, 1, 0, 1, 0);
    m_file->WaitForCompletion();
    m_size = m_file->GetSize();
    m_data = (char*)fn_801D15B8(0, m_size, 0x80);
    m_file->ReadAsync(m_data, m_size);
    m_file->WaitForCompletion();
}

// 0x801210C8
FileReader::~FileReader() {
    if (m_file) {
        m_file->Release();
    }
    if (m_data) {
        fn_801D1654(0, m_data);
    }
}

// 0x8012113C
bool FileReader::IsOpen() {
    if (m_file->IsOpen()) {
        return true;
    }
    return false;
}

// 0x80121180
bool FileReader::IsEOF() {
    if (m_data == 0) {
        return true;
    }
    if (m_pos >= m_size) {
        return true;
    }
    return false;
}

// 0x801211B4
// NONMATCHING: register allocation of the copy loop (r3/r4/r5 permuted)
void FileReader::ReadLine(char* buffer, int size) {
    if (IsOpen()) {
        char* p = buffer;
        int n = 0;
        while (m_data[m_pos] != '\n' && m_data[m_pos] != '\r' && m_pos < m_size) {
            if (n < size) {
                *p = m_data[m_pos];
            }
            m_pos++;
            n++;
            p++;
        }
        while (m_data[m_pos] == '\n' || m_data[m_pos] == '\r') {
            m_pos++;
        }
        if (n < size) {
            buffer[n] = 0;
        } else {
            buffer[size - 1] = 0;
        }
    }
}

inline unsigned int Hash(const char* s) {
    unsigned int h = 0;
    while (*s) {
        h = (h << 4) + *s++;
        unsigned int g = h & 0xF0000000;
        if (g) {
            h = h ^ (g >> 24) ^ g;
        }
    }
    return h;
}

// 0x801212BC
HashTable::HashTable(unsigned int capacity) {
    m_count = 0;
    m_capacity = capacity;
    m_entries = new HashEntry*[capacity];
    memset(m_entries, 0, capacity * sizeof(HashEntry*));
}

// 0x80121314
HashTable::~HashTable() {
    for (unsigned int i = 0; i < m_count; i++) {
        delete m_entries[i];
    }
    delete[] m_entries;
}

// 0x801213A0
// NONMATCHING: new char[strlen(name) + 1] emits a no-op clrrwi here that the target lacks, which shifts the inlined ELF hash registers
void* HashTable::Add(const char* name, void* value) {
    if (m_count == m_capacity) {
        m_capacity *= 2;
        HashEntry** old = m_entries;
        m_entries = new HashEntry*[m_capacity];
        memcpy(m_entries, old, sizeof(old));
        delete[] old;
    }
    unsigned int hash = Hash(name);
    for (unsigned int i = 0; i < m_count; i++) {
        if (m_entries[i]->m_hash == hash) {
            m_entries[i]->m_collisions++;
        }
    }
    HashEntry* entry = new HashEntry;
    if (entry) {
        entry->m_name = new char[strlen(name) + 1];
        strcpy(entry->m_name, name);
        entry->m_hash = Hash(entry->m_name);
        entry->m_value = value;
        entry->m_collisions = 0;
    }
    m_entries[m_count++] = entry;
    return value;
}

// 0x80121530
void* HashTable::Find(const char* name) {
    HashEntry* entry = FindEntry(name);
    if (entry) {
        return entry->m_value;
    }
    return 0;
}

// 0x80121564
int HashTable::GetCount() {
    return m_count;
}

// 0x8012156C
const char* HashTable::GetName(int index) {
    return m_entries[index]->m_name;
}

// 0x80121580
HashEntry* HashTable::FindEntry(const char* name) {
    unsigned int hash = Hash(name);
    for (unsigned int i = 0; i < m_count; i++) {
        if (m_entries[i]->m_hash == hash) {
            if (m_entries[i]->m_collisions == 0) {
                return m_entries[i];
            }
            if (strcmp(name, m_entries[i]->m_name) == 0) {
                return m_entries[i];
            }
        }
    }
    return 0;
}

// 0x80121654
void* HashTable::GetValue(unsigned int index) {
    if (index < m_count) {
        return m_entries[index]->m_value;
    }
    return 0;
}

#pragma optimize_for_size reset


// @rename 0x8011FE38 __dt__Q27Console11InterpreterFv
