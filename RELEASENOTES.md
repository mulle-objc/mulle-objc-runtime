### 0.30.2








* Add API TOC entry for ``_mulle_objc_infraclass_update_standardimpmask`,` which recomputes only the families in `familybits` and atomic-ANDs them into the mask.



* adding a method list now invalidates only the affected method families and their subclasses, instead of recomputing the mask for the whole class family, reducing work during method addition
* opaque struct and union type encodings (`{name=}` and `(name=)`) are now parsed correctly in method signatures instead of being misread as member lists




* runtime now requires mulle-core `[0.11.0, 0.12.0)` and mulle-core-all-load `[0.10.0, 0.11.0)`
* API TOC documents ``_mulle_objc_loadinfo_propertylist_sorted`` (0x40), which lets the loader skip re-sorting property lists that are already sorted, independently of ``_mulle_objc_loadinfo_unsorted``


feature: add independent property list sorting control to the loader

* new ``_mulle_objc_loadinfo_propertylist_sorted`` loadinfo bit lets a
  compilation mark its property lists as already sorted
* the loader now sorts property lists separately from methods, ivars and
  protocols, so pre-sorted properties are no longer re-sorted at load time
* loadinfo bit dumps now report the `propsorted` flag



* fix the +load call queue walker to use a properly typed callback, avoiding undefined behavior when classes perform +load
* add a public include.h header exposing the `MULLE_OBJC_RUNTIME_GLOBAL` export macros to C consumers

### 0.30.1





* Add API TOC entry for ``_mulle_objc_infraclass_update_standardimpmask`,` which recomputes only the families in `familybits` and atomic-ANDs them into the mask.



* adding a method list now invalidates only the affected method families and their subclasses, instead of recomputing the mask for the whole class family, reducing work during method addition
* opaque struct and union type encodings (`{name=}` and `(name=)`) are now parsed correctly in method signatures instead of being misread as member lists




* runtime now requires mulle-core `[0.11.0, 0.12.0)` and mulle-core-all-load `[0.10.0, 0.11.0)`
* API TOC documents ``_mulle_objc_loadinfo_propertylist_sorted`` (0x40), which lets the loader skip re-sorting property lists that are already sorted, independently of ``_mulle_objc_loadinfo_unsorted``


feature: add independent property list sorting control to the loader

* new ``_mulle_objc_loadinfo_propertylist_sorted`` loadinfo bit lets a
  compilation mark its property lists as already sorted
* the loader now sorts property lists separately from methods, ivars and
  protocols, so pre-sorted properties are no longer re-sorted at load time
* loadinfo bit dumps now report the `propsorted` flag



* fix the +load call queue walker to use a properly typed callback, avoiding undefined behavior when classes perform +load
* add a public include.h header exposing the `MULLE_OBJC_RUNTIME_GLOBAL` export macros to C consumers

## 0.30.0



* new standardimpmask fast path tracks which method families still use a class's default implementation, speeding up dispatch and cache invalidation
* class load wait queues and the universe registry now use lock-free concurrent hashtables, allowing multi-threaded removal and relaxing single-threaded assumptions
* new ``mulle_objc_universe_set_stacktrace_callback`` API lets applications install a custom stacktrace callback for runtime failure, inconsistency, and not-found aborts
* class posing `(`patch_infraclass`)` now re-registers the posed-away superclass under a unique `%`-prefixed class id, fixing a teardown leak; it now requires a superclass and refuses fast classes
* threadinfo gains a separate `objectallocator` so per-thread instance reuse works while infrastructure allocations stay untracked by the test allocator



* added missing copyright headers in generic and standalone source files
* fixed incorrect filenames in several header comment blocks
* updated README with documentation and guide links
* added trailing newline at end of retain-release source file
