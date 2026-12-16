USAGE
=====
These headers reconstruct the CodeWarrior GC 1.2.5 MSL C++ library as the game was built with
it (-O4,p -inline auto -Cpp_exceptions off -RTTI on). Include them with the "msl/" prefix, e.g.

    #include "msl/vector"
    #include "msl/stack"     // pulls in msl/deque and msl/cdeque
    #include "msl/map"       // pulls in msl/tree, msl/utility, msl/functional
    #include "msl/set"

The include path ("-i include") comes from configure.py and must not be changed, so always write
the "msl/" prefix. Do not add a separate std stand-in for a container that exists here; extend
the header instead and re-check every unit that includes it (python tools/match.py game/<unit>.cpp).

Files
-----
  mslconfig   fprintf/abort/__files declarations, __msl_error(), placement new, size_t/ptrdiff_t.
              With exceptions off an MSL check prints to stderr (&__files[2]) and calls abort().
              Other headers may declare __files / placement new themselves if they guard them
              with _MSL_FILE_DECLARED / _MSL_PLACEMENT_NEW.
  memory      allocator<T> (empty; allocate() checks "Memory allocation failure"),
              __compressed_pair<T1,T2> (T1 as empty base, T2 stored).
  iterator    iterator tags, iterator_traits, distance().
  algorithm   min, max, swap (NOT inline: the game has out-of-line swap<> instances), copy
              (one-level != loop), __copy<T*,T*> (the unrolled "<" pointer loop used by vector),
              copy_backward, fill, fill_n.
  utility     pair.            functional  less.
  vector      __vector_imp<T,A> { cap (allocator as empty base) 0x0, size 0x4, data 0x8 }.
              vector<T*> wraps __vector_imp<const void*>, so every pointer vector shares
              push_back 0x800065C4 / reserve 0x80006778.
  cdeque      __cdeque<T,A> circular buffer { cap 0x0, size 0x4, start 0x8, data 0xc } with
              12-byte iterators { cont, idx, ptr }. Pointer users share __cdeque<const void*>.
  deque       deque<T,A> : __deque_buf_size (block size, 0x0), member __deque_map<const void*> (block map,
              0x4) { start 0x14, size 0x18 }; 24-byte iterators. Default block size 128.
              deque<T*> wraps __deque_imp<const void*> (no element destruction), so pointer
              deques share its ctor/tear_down/grow_buf_back; the map dtor is 0x8006D104.
  stack       stack<T, Container = deque<T> > { Container c; }.
  tree        __tree_node_base { left, right, parent|colour }, __tree_algo<int> (balance/rotate),
              __tree<T,Compare> { size 0x0, header (root) 0x4, pair<Compare, leftmost> 0x8 }.
              destroy() runs the value's destructor through one extra inline helper
              (__tree_destroy) before operator delete; that level makes CW inline two recursion
              levels and call the value dtor out of line at the innermost (0x800194B4).
  map, set    thin wrappers over __tree (map::find uses a key_holder lookup key). set::insert
              copies the tree's pair<iterator,bool> into a new pair (two frame slots per call).
              __tree::create_node allocates through allocator<node>().allocate(1).
  list        list<T,A> { size 0x0, end node { prev, next } 0x4 }; nodes { prev, next, value }.
              size_ is a __list_size wrapper. iterator / const_iterator hold a node_base*
              (no user copy ctor: adding one breaks callers). The ctor copies an uninitialised
              node temporary into the end node (leaf frame 0x20). insert checks the
              "list::insert length error", allocates with allocator<node>().allocate(1),
              constructs via Allocator().construct, links and returns the node. The copy ctor
              loops insert(end(), *i) (inlined, since insert is emitted first). The range ctor
              and assign dispatch on iterator_traits<>::iterator_category (typedef it first: CW
              rejects `typename X::y()` expressions) to __init / __assign(input_iterator_tag);
              __assign copies over existing nodes, builds the tail in a tmp list, then
              splice(j, tmp) or erase(j, __end_tmp()) (end() through a named local: one more
              frame slot). splice / erase use static link() / unlink(). Template instances are
              deduped across TUs, so element type names must agree (CMemoryCardSlotInfo,
              MemCardInfo; see game/CGuiScreenLoad.h).

Codegen notes (see also docs/DECOMP.md "Codegen lessons")
----------------------------------------------------------
* CW inlines at most ~4 nested levels; deeper calls become out-of-line weak functions, so the
  number of wrapper layers in these headers is significant. Default arguments and accessor calls
  (alloc(), cap()) each cost a level; that is why the bodies use cap_.second() / Allocator() in
  places. Destructor chains run out of depth sooner than other calls.
* Members defined out of class (e.g. vector::reserve, __cdeque::push_back, the iterator +=) are
  not auto-inlined, which matches the out-of-line calls in the target.
* An inlined helper that returns a value (e.g. allocator::allocate) costs one 8-byte stack slot;
  a literal bound to a const T& parameter is materialised as an anonymous .sdata constant.
* The deque members that the target calls out of line through __cdeque iterator constructors
  (0x80014DE4/0x80014E00/0x80014F34) are not reproduced yet: our build inlines them. CW's
  template instantiation order appears to decide this, not the depth limit.
