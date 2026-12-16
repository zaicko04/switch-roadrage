#include "destructors.cpp"
#include <cassert>
static int calls;
extern "C" void *destroy_fn_801471E8(void *self){++calls;return self;}
int main(){
    int local=1;
    fn_801471E8(nullptr,1);
    fn_801471E8(&local,-1);
    fn_801471E8(&local,0);
    fn_801471E8(::operator new(32),1);
    assert(calls==3);
}
