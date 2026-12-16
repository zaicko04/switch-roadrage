// UNIT-NOTE: the Console builtin types TU: .text 0x8012167C-0x80122020, .data
// 0x8024B990-0x8024B9C8, .sdata 0x802A4E08-0x802A4E64. Not a provisional unit of its own yet:
// it sits at the end of game/Console_ObjectScripter.cpp's range, which includes this file.
// Built optimised for size like the ObjectScripter TU.
#pragma optimize_for_size on

#include "game/Console_ObjectScripter.h"
#include "game/Console_ObjectScripterTodo.h"

// TODO(header): MSL C
extern "C" int sprintf(char* buf, const char* fmt, ...);
extern "C" int fn_800FF970(const char* s, const char* fmt, ...); // sscanf
extern "C" char* strcpy(char* dst, const char* src);
extern "C" int atoi(const char* s);
extern "C" double fn_80100F8C(const char* s); // atof
// end TODO(header)

// TODO(header): the console small-block pool (0x802A9830, created by ObjectScripter)
extern Pool* sConsolePool;
extern "C" void* fn_801547C0(Pool* pool, unsigned int size); // Allocate
// end TODO(header)

struct ConsoleVector {
    float x; // 0x0
    float y; // 0x4
    float z; // 0x8
};

struct ConsoleColour {
    unsigned char blue;  // 0x0
    unsigned char green; // 0x1
    unsigned char red;   // 0x2
    unsigned char alpha; // 0x3
};

// 0x8012167C
static int IntAsInt(int* value) {
    return *value;
}

// 0x80121684
static void IntPrint(char* out, int* value) {
    sprintf(out, "%d", *value);
}

// 0x801216B0
static void IntSet(const char* string, int* value) {
    *value = atoi(string);
}

// 0x801216E0
static void* IntCreate() {
    return fn_801547C0(sConsolePool, sizeof(int));
}

// 0x80121708
static void IntDestroy(int* value) {}

// 0x8012170C
static int FloatAsInt(float* value) {
    return *value;
}

// 0x80121728
static void FloatPrint(char* out, float* value) {
    sprintf(out, "%.4f", *value);
}

// 0x80121754
static void FloatSet(const char* string, float* value) {
    *value = fn_80100F8C(string);
}

// 0x80121788
static void* FloatCreate() {
    return fn_801547C0(sConsolePool, sizeof(float));
}

// 0x801217B0
static void FloatDestroy(float* value) {
    delete value;
}

// 0x801217D0
static void StringPrint(char* out, char* value) {
    strcpy(out, value);
}

// 0x801217F0
static void StringSet(const char* string, char* value) {
    strcpy(value, string);
}

// 0x8012181C
static void* StringCreate() {
    return fn_801547C0(sConsolePool, 256);
}

// 0x80121844
static void StringDestroy(char* value) {}

// 0x80121848
static void VectorPrint(char* out, ConsoleVector* value) {
    sprintf(out, "( %f %f %f )", value->x, value->y, value->z);
}

// 0x80121884
// NONMATCHING: scheduling of the format-string address (target: lis r4 ... addi r4 after crclr)
static void VectorSet(const char* string, ConsoleVector* value) {
    fn_800FF970(string, "%f %f %f", &value->x, &value->y, &value->z);
}

// 0x801218BC
static void* VectorCreate() {
    return fn_801547C0(sConsolePool, sizeof(ConsoleVector));
}

// 0x801218E4
static void VectorDestroy(ConsoleVector* value) {}

// 0x801218E8
static void ColourPrint(char* out, ConsoleColour* value) {
    sprintf(out, "(%u %u %u %u)", value->red, value->green, value->blue, value->alpha);
}

// 0x80121928
// NONMATCHING: scheduling of the sscanf argument setup (target computes r5/r6/r8 before mr r4, r7 after)
static void ColourSet(const char* string, ConsoleColour* value) {
    int alpha;
    int red;
    int green;
    int blue;
    fn_800FF970(string, "%d %d %d %d", &red, &green, &blue, &alpha);
    value->blue = (char)blue;
    value->green = (char)green;
    value->red = (char)red;
    value->alpha = (char)alpha;
}

// 0x801219A4
static void* ColourCreate() {
    return fn_801547C0(sConsolePool, sizeof(ConsoleColour));
}

// 0x801219CC
static void ColourDestroy(ConsoleColour* value) {}

#pragma dont_inline on
namespace Console {

// 0x801219D0
void RegisterTypes(ObjectScripter* scripter) {
    Class* cls = new Class("int", 0, 0x40);
    cls->AddMethod(new tFunction("as_int", (void*)IntAsInt, "", 0, 0));
    cls->AddMethod(new tFunction("print", (void*)IntPrint, "s", 0, 0));
    cls->AddMethod(new tFunction("set", (void*)IntSet, "s", 0, 0));
    cls->AddMethod(new tFunction("create", (void*)IntCreate, "", 0, 0));
    cls->AddMethod(new tFunction("destroy", (void*)IntDestroy, "", 0, 0));
    scripter->AddClass(cls);

    cls = new Class("float", 0, 0x40);
    cls->AddMethod(new tFunction("as_int", (void*)FloatAsInt, "", 0, 0));
    cls->AddMethod(new tFunction("print", (void*)FloatPrint, "s", 0, 0));
    cls->AddMethod(new tFunction("set", (void*)FloatSet, "s", 0, 0));
    cls->AddMethod(new tFunction("create", (void*)FloatCreate, "", 0, 0));
    cls->AddMethod(new tFunction("destroy", (void*)FloatDestroy, "", 0, 0));
    scripter->AddClass(cls);

    cls = new Class("string", 0, 0x40);
    cls->AddMethod(new tFunction("print", (void*)StringPrint, "s", 0, 0));
    cls->AddMethod(new tFunction("set", (void*)StringSet, "s", 0, 0));
    cls->AddMethod(new tFunction("create", (void*)StringCreate, "", 0, 0));
    cls->AddMethod(new tFunction("destroy", (void*)StringDestroy, "", 0, 0));
    scripter->AddClass(cls);

    cls = new Class("vector", 0, 0x40);
    cls->AddMethod(new tFunction("print", (void*)VectorPrint, "s", 0, 0));
    cls->AddMethod(new tFunction("set", (void*)VectorSet, "s", 0, 0));
    cls->AddMethod(new tFunction("create", (void*)VectorCreate, "", 0, 0));
    cls->AddMethod(new tFunction("destroy", (void*)VectorDestroy, "", 0, 0));
    scripter->AddClass(cls);

    cls = new Class("colour", 0, 0x40);
    cls->AddMethod(new tFunction("print", (void*)ColourPrint, "s", 0, 0));
    cls->AddMethod(new tFunction("set", (void*)ColourSet, "s", 0, 0));
    cls->AddMethod(new tFunction("create", (void*)ColourCreate, "", 0, 0));
    cls->AddMethod(new tFunction("destroy", (void*)ColourDestroy, "", 0, 0));
    scripter->AddClass(cls);
}

} // namespace Console
#pragma dont_inline reset

#pragma optimize_for_size reset
