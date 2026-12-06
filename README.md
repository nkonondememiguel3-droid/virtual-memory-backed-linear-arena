# project name

Virtual Memory Backed Linear Arena.

A virtual-memory-backed linear arena is a memory allocator that reserves a massive, contiguous block of virtual address space up front from the operating system (often several gigabytes), while only mapping actual physical RAM pages as your program uses them.

It solves the biggest limitation of a standard fixed-buffer arena—running out of space—without needing linked lists of disconnected memory chunks.

## resources

[untangling-lifetimes-the-arena-allocator](https://www.dgtlgrove.com/p/untangling-lifetimes-the-arena-allocator)

[vmbla](https://www.google.com/search?q=best+arena+implementation+in+C+language&client=firefox-b-d&hs=J57q&sca_esv=4c0fad296956e240&sxsrf=AKL5yDinI95MkVRaaTf_uCTBgIllPJd0hw%3A1796513059546&fbs=ACAhTvxDTS-ni9snbvXAFbgMPtDHaSo6RM6EHvAYxpCen5QvYPxBmaPO2-g8Pi3tFreRbykyVLlqeSwW9nr7u0iZvFoViPpP2OFb125xFwfyfr0w_6rOWLNycNpQouoB0-DaA9uBb1n_nI6KiRS6MzQsopekTC-kLDhQP22Oz5ubDSGpDGm3DbMe8ltyE8zdlIOpdzvPXQ9V-MDDB0YYFWcQflt036GNjA&aep=1&ntc=1&cs=0&sa=X&ved=2ahUKEwjF7f3VtL2YAxW2SvEDHRNCN30Q2J8OegQIFRAD&biw=1696&bih=816&dpr=1.13&mstk=AUtExfDuDhPhObUKaT13i1rhJN-pr6YOf1lO8nfdko2pqCKPdSK6X01j9qTxxzzQjvDUdYMYqv0rtvg-EuLZFa7epTLX60fTpiQOuo_AH4C__IhkOXmrcE1NgLGoa9s274oVRqnM_yR65wNYRPLns2e7JdjvY2XWyHPjsas&csuir=1&mtid=Jp0Ua_yuC_rkxc8Pl9DwsQU&udm=50)

[VirtualAlloc function documentation](https://learn.microsoft.com/en-us/windows/win32/api/memoryapi/nf-memoryapi-virtualalloc#parameters)
