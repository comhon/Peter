/* The editor of Peter makes its global objects (the empty icon, the empty sprite ...) by hand, after it has started the memory manager
   and made the data of those objects (the original startup code calls InitTerm for it).  The constructors of the editor's own files
   are therefore not given to the startup code of the C library, they are collected here, and the editor runs them at that place.
   Used with GNU ld and lld:   -Wl,-T,petinit.ld   (the pattern is the directory of the objects of the editor) */
SECTIONS
{
	.petinit_array : ALIGN(8)
	{
		PROVIDE_HIDDEN (__petinit_start = .);
		KEEP (*petedit.dir/src/ed/*.o(.init_array .init_array.* .ctors .ctors.*))
		PROVIDE_HIDDEN (__petinit_end = .);
	}
}
INSERT AFTER .data;
