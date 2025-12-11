#ifndef __IFFT_1024_3914_H__
#define __IFFT_1024_3914_H__

#include "pass_fail.h"

// NOTE: whichever file includes ifft_1024_3914.h must include flush_config_word_data.h ONE TIME only
#include "flush_config_word.h"

#include "config_word_cmul_rx4_0f.h"

////////////////////////////
//
//  Although it violates the c "rules"
//  this file is a .h only.  This means that
//  if two different libraries depend on this file, we will have
//  compile problems.  However if only main.c includes this file
//  then we prevent other main.c (that dont include this) from linking / compiling
//  this could be fixed "the right way" with a Makefile overhaul (makefile_single_riscv.mk)
//


// replaced by included .h file
// VMEM_SECTION unsigned int data_cfg[16] = {0x0f0f0f0f, 0x0f0f0f0f, 0x0f0f0f0f, 0x0f0f0f0f, 0x020202, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

VMEM_SECTION unsigned int ifft_tw0[16] =  {0x00004000, 0x00004000, 0x00004000, 0x00004000, 0x00004000, 0x00004000, 0x00004000, 0x00004000, 0x00004000, 0x00004000, 0x00004000, 0x00004000, 0x00004000, 0x00004000, 0x00004000, 0x00004000};

VMEM_SECTION unsigned int ifft_tw1[16] =  {0x00004000, 0x00004000, 0x00004000, 0x00004000, 0x00004000, 0xe7823b21, 0xd2bf2d41, 0xc4df187e, 0x00004000, 0xd2bf2d41, 0xc0000000, 0xd2bfd2bf, 0x00004000, 0xc4df187e, 0xd2bfd2bf, 0x187ec4df};

VMEM_SECTION unsigned int ifft_tw20[64] = {0x00004000, 0x00004000, 0x00004000, 0x00004000, 0x00004000, 0xe7823b21, 0xd2bf2d41, 0xc4df187e, 0x00004000, 0xd2bf2d41, 0xc0000000, 0xd2bfd2bf, 0x00004000, 0xc4df187e, 0xd2bfd2bf, 0x187ec4df,
                                      0x00004000, 0xf9ba3fb1, 0xf3843ec5, 0xed6c3d3f, 0x00004000, 0xe1d53871, 0xcac9238e, 0xc04f0646, 0x00004000, 0xce87289a, 0xc13bf384, 0xe1d5c78f, 0x00004000, 0xc2c11294, 0xdc72cac9, 0x289ace87,
                                      0x00004000, 0xf3843ec5, 0xe7823b21, 0xdc723537, 0x00004000, 0xdc723537, 0xc4df187e, 0xc13bf384, 0x00004000, 0xcac9238e, 0xc4dfe782, 0xf384c13b, 0x00004000, 0xc13b0c7c, 0xe782c4df, 0x3537dc72,
                                      0x00004000, 0xed6c3d3f, 0xdc723537, 0xce87289a, 0x00004000, 0xd7663179, 0xc13b0c7c, 0xc78fe1d5, 0x00004000, 0xc78f1e2b, 0xcac9dc72, 0x0646c04f, 0x00004000, 0xc04f0646, 0xf384c13b, 0x3d3fed6c};

VMEM_SECTION unsigned int ifft_tw30[256] = {0x00004000, 0x00004000, 0x00004000, 0x00004000, 0x00004000, 0xe7823b21, 0xd2bf2d41, 0xc4df187e, 0x00004000, 0xd2bf2d41, 0xc0000000, 0xd2bfd2bf, 0x00004000, 0xc4df187e, 0xd2bfd2bf, 0x187ec4df,
                                       0x00004000, 0xfe6e3ffb, 0xfcdc3fec, 0xfb4b3fd4, 0x00004000, 0xe6113a82, 0xd0942afb, 0xc33b1413, 0x00004000, 0xd1a62c21, 0xc014fcdc, 0xd632cf8a, 0x00004000, 0xc44a1709, 0xd505d094, 0x1cc6c6d5,
                                       0x00004000, 0xfcdc3fec, 0xf9ba3fb1, 0xf69c3f4f, 0x00004000, 0xe4a339db, 0xce87289a, 0xc1eb0f8d, 0x00004000, 0xd0942afb, 0xc04ff9ba, 0xd9e0cc98, 0x00004000, 0xc3be1590, 0xd766ce87, 0x20e7c91b,
                                       0x00004000, 0xfb4b3fd4, 0xf69c3f4f, 0xf1fa3e72, 0x00004000, 0xe33a392b, 0xcc982620, 0xc0f10af1, 0x00004000, 0xcf8a29ce, 0xc0b1f69c, 0xddc3c9ee, 0x00004000, 0xc33b1413, 0xd9e0cc98, 0x24dacbad,
                                       0x00004000, 0xf9ba3fb1, 0xf3843ec5, 0xed6c3d3f, 0x00004000, 0xe1d53871, 0xcac9238e, 0xc04f0646, 0x00004000, 0xce87289a, 0xc13bf384, 0xe1d5c78f, 0x00004000, 0xc2c11294, 0xdc72cac9, 0x289ace87,
                                       0x00004000, 0xf82a3f85, 0xf0733e15, 0xe8f73bb6, 0x00004000, 0xe07437b0, 0xc91b20e7, 0xc0050192, 0x00004000, 0xcd8c2760, 0xc1ebf073, 0xe611c57e, 0x00004000, 0xc2511112, 0xdf19c91b, 0x2c21d1a6,
                                       0x00004000, 0xf69c3f4f, 0xed6c3d3f, 0xe4a339db, 0x00004000, 0xdf1936e5, 0xc78f1e2b, 0xc014fcdc, 0x00004000, 0xcc982620, 0xc2c1ed6c, 0xea70c3be, 0x00004000, 0xc1eb0f8d, 0xe1d5c78f, 0x2f6cd505,
                                       0x00004000, 0xf50f3f0f, 0xea703c42, 0xe07437b0, 0x00004000, 0xddc33612, 0xc6251b5d, 0xc07bf82a, 0x00004000, 0xcbad24da, 0xc3beea70, 0xeeeec251, 0x00004000, 0xc18e0e06, 0xe4a3c625, 0x3274d8a0,
                                       0x00004000, 0xf3843ec5, 0xe7823b21, 0xdc723537, 0x00004000, 0xdc723537, 0xc4df187e, 0xc13bf384, 0x00004000, 0xcac9238e, 0xc4dfe782, 0xf384c13b, 0x00004000, 0xc13b0c7c, 0xe782c4df, 0x3537dc72,
                                       0x00004000, 0xf1fa3e72, 0xe4a339db, 0xd8a03274, 0x00004000, 0xdb263453, 0xc3be1590, 0xc251eeee, 0x00004000, 0xc9ee223d, 0xc625e4a3, 0xf82ac07b, 0x00004000, 0xc0f10af1, 0xea70c3be, 0x37b0e074,
                                       0x00004000, 0xf0733e15, 0xe1d53871, 0xd5052f6c, 0x00004000, 0xd9e03368, 0xc2c11294, 0xc3beea70, 0x00004000, 0xc91b20e7, 0xc78fe1d5, 0xfcdcc014, 0x00004000, 0xc0b10964, 0xed6cc2c1, 0x39dbe4a3,
                                       0x00004000, 0xeeee3daf, 0xdf1936e5, 0xd1a62c21, 0x00004000, 0xd8a03274, 0xc1eb0f8d, 0xc57ee611, 0x00004000, 0xc8501f8c, 0xc91bdf19, 0x0192c005, 0x00004000, 0xc07b07d6, 0xf073c1eb, 0x3bb6e8f7,
                                       0x00004000, 0xed6c3d3f, 0xdc723537, 0xce87289a, 0x00004000, 0xd7663179, 0xc13b0c7c, 0xc78fe1d5, 0x00004000, 0xc78f1e2b, 0xcac9dc72, 0x0646c04f, 0x00004000, 0xc04f0646, 0xf384c13b, 0x3d3fed6c,
                                       0x00004000, 0xebed3cc5, 0xd9e03368, 0xcbad24da, 0x00004000, 0xd6323076, 0xc0b10964, 0xc9eeddc3, 0x00004000, 0xc6d51cc6, 0xcc98d9e0, 0x0af1c0f1, 0x00004000, 0xc02c04b5, 0xf69cc0b1, 0x3e72f1fa,
                                       0x00004000, 0xea703c42, 0xd7663179, 0xc91b20e7, 0x00004000, 0xd5052f6c, 0xc04f0646, 0xcc98d9e0, 0x00004000, 0xc6251b5d, 0xce87d766, 0x0f8dc1eb, 0x00004000, 0xc0140324, 0xf9bac04f, 0x3f4ff69c,
                                       0x00004000, 0xe8f73bb6, 0xd5052f6c, 0xc6d51cc6, 0x00004000, 0xd3df2e5a, 0xc0140324, 0xcf8ad632, 0x00004000, 0xc57e19ef, 0xd094d505, 0x1413c33b, 0x00004000, 0xc0050192, 0xfcdcc014, 0x3fd4fb4b};

VMEM_SECTION unsigned int ifft_tw400[1024] = {0x00004000, 0x00004000, 0x00004000, 0x00004000, 0x00004000, 0xe7823b21, 0xd2bf2d41, 0xc4df187e, 0x00004000, 0xd2bf2d41, 0xc0000000, 0xd2bfd2bf, 0x00004000, 0xc4df187e, 0xd2bfd2bf, 0x187ec4df,
                                         0x00004000, 0xff9b4000, 0xff373fff, 0xfed23ffd, 0x00004000, 0xe7253afa, 0xd2312cb2, 0xc46e1766, 0x00004000, 0xd2782cfa, 0xc001ff37, 0xd396d1eb, 0x00004000, 0xc4b91821, 0xd34ed231, 0x1993c555,
                                         0x00004000, 0xff373fff, 0xfe6e3ffb, 0xfda53ff5, 0x00004000, 0xe6c93ad3, 0xd1a62c21, 0xc403164c, 0x00004000, 0xd2312cb2, 0xc005fe6e, 0xd471d11c, 0x00004000, 0xc49317c4, 0xd3dfd1a6, 0x1aa7c5d0,
                                         0x00004000, 0xfed23ffd, 0xfda53ff5, 0xfc783fe7, 0x00004000, 0xe66d3aab, 0xd11c2b8f, 0xc39c1531, 0x00004000, 0xd1eb2c6a, 0xc00bfda5, 0xd550d051, 0x00004000, 0xc46e1766, 0xd471d11c, 0x1bb8c650,
                                         0x00004000, 0xfe6e3ffb, 0xfcdc3fec, 0xfb4b3fd4, 0x00004000, 0xe6113a82, 0xd0942afb, 0xc33b1413, 0x00004000, 0xd1a62c21, 0xc014fcdc, 0xd632cf8a, 0x00004000, 0xc44a1709, 0xd505d094, 0x1cc6c6d5,
                                         0x00004000, 0xfe093ff8, 0xfc133fe1, 0xfa1e3fbb, 0x00004000, 0xe5b53a59, 0xd00e2a65, 0xc2df12f4, 0x00004000, 0xd1612bd8, 0xc01ffc13, 0xd719cec7, 0x00004000, 0xc42616ab, 0xd59bd00e, 0x1dd3c75f,
                                         0x00004000, 0xfda53ff5, 0xfb4b3fd4, 0xf8f23f9c, 0x00004000, 0xe5593a30, 0xcf8a29ce, 0xc28811d3, 0x00004000, 0xd11c2b8f, 0xc02cfb4b, 0xd802ce08, 0x00004000, 0xc403164c, 0xd632cf8a, 0x1edcc7ee,
                                         0x00004000, 0xfd403ff1, 0xfa823fc4, 0xf7c73f78, 0x00004000, 0xe4fe3a06, 0xcf072935, 0xc23710b1, 0x00004000, 0xd0d82b45, 0xc03cfa82, 0xd8efcd4e, 0x00004000, 0xc3e015ee, 0xd6cbcf07, 0x1fe3c882,
                                         0x00004000, 0xfcdc3fec, 0xf9ba3fb1, 0xf69c3f4f, 0x00004000, 0xe4a339db, 0xce87289a, 0xc1eb0f8d, 0x00004000, 0xd0942afb, 0xc04ff9ba, 0xd9e0cc98, 0x00004000, 0xc3be1590, 0xd766ce87, 0x20e7c91b,
                                         0x00004000, 0xfc783fe7, 0xf8f23f9c, 0xf5723f20, 0x00004000, 0xe44839b0, 0xce0827fe, 0xc1a40e68, 0x00004000, 0xd0512ab0, 0xc064f8f2, 0xdad4cbe7, 0x00004000, 0xc39c1531, 0xd802ce08, 0x21e8c9b8,
                                         0x00004000, 0xfc133fe1, 0xf82a3f85, 0xf4493eeb, 0x00004000, 0xe3ee3984, 0xcd8c2760, 0xc1630d41, 0x00004000, 0xd00e2a65, 0xc07bf82a, 0xdbcbcb3a, 0x00004000, 0xc37b14d2, 0xd8a0cd8c, 0x22e7ca5b,
                                         0x00004000, 0xfbaf3fdb, 0xf7633f6b, 0xf3213eb1, 0x00004000, 0xe3943958, 0xcd1126c1, 0xc1280c1a, 0x00004000, 0xcfcc2a1a, 0xc095f763, 0xdcc5ca92, 0x00004000, 0xc35b1473, 0xd93fcd11, 0x23e2cb01,
                                         0x00004000, 0xfb4b3fd4, 0xf69c3f4f, 0xf1fa3e72, 0x00004000, 0xe33a392b, 0xcc982620, 0xc0f10af1, 0x00004000, 0xcf8a29ce, 0xc0b1f69c, 0xddc3c9ee, 0x00004000, 0xc33b1413, 0xd9e0cc98, 0x24dacbad,
                                         0x00004000, 0xfae63fcc, 0xf5d53f30, 0xf0d53e2d, 0x00004000, 0xe2e038fd, 0xcc21257e, 0xc0c009c7, 0x00004000, 0xcf482981, 0xc0d0f5d5, 0xdec3c94f, 0x00004000, 0xc31c13b4, 0xda82cc21, 0x25cfcc5d,
                                         0x00004000, 0xfa823fc4, 0xf50f3f0f, 0xefb03de3, 0x00004000, 0xe28738cf, 0xcbad24da, 0xc095089d, 0x00004000, 0xcf072935, 0xc0f1f50f, 0xdfc6c8b5, 0x00004000, 0xc2fd1354, 0xdb26cbad, 0x26c1cd11,
                                         0x00004000, 0xfa1e3fbb, 0xf4493eeb, 0xee8d3d93, 0x00004000, 0xe22d38a1, 0xcb3a2435, 0xc06f0772, 0x00004000, 0xcec728e7, 0xc115f449, 0xe0ccc81f, 0x00004000, 0xc2df12f4, 0xdbcbcb3a, 0x27afcdca,
                                         0x00004000, 0xf9ba3fb1, 0xf3843ec5, 0xed6c3d3f, 0x00004000, 0xe1d53871, 0xcac9238e, 0xc04f0646, 0x00004000, 0xce87289a, 0xc13bf384, 0xe1d5c78f, 0x00004000, 0xc2c11294, 0xdc72cac9, 0x289ace87,
                                         0x00004000, 0xf9563fa7, 0xf2bf3e9d, 0xec4c3ce4, 0x00004000, 0xe17c3842, 0xca5b22e7, 0xc034051a, 0x00004000, 0xce47284c, 0xc163f2bf, 0xe2e0c703, 0x00004000, 0xc2a51234, 0xdd19ca5b, 0x2981cf48,
                                         0x00004000, 0xf8f23f9c, 0xf1fa3e72, 0xeb2e3c85, 0x00004000, 0xe1243812, 0xc9ee223d, 0xc01f03ed, 0x00004000, 0xce0827fe, 0xc18ef1fa, 0xe3eec67c, 0x00004000, 0xc28811d3, 0xddc3c9ee, 0x2a65d00e,
                                         0x00004000, 0xf88e3f91, 0xf1363e45, 0xea123c20, 0x00004000, 0xe0cc37e1, 0xc9832193, 0xc00f02c0, 0x00004000, 0xcdca27af, 0xc1bbf136, 0xe4fec5fa, 0x00004000, 0xc26d1173, 0xde6dc983, 0x2b45d0d8,
                                         0x00004000, 0xf82a3f85, 0xf0733e15, 0xe8f73bb6, 0x00004000, 0xe07437b0, 0xc91b20e7, 0xc0050192, 0x00004000, 0xcd8c2760, 0xc1ebf073, 0xe611c57e, 0x00004000, 0xc2511112, 0xdf19c91b, 0x2c21d1a6,
                                         0x00004000, 0xf7c73f78, 0xefb03de3, 0xe7df3b47, 0x00004000, 0xe01d377e, 0xc8b5203a, 0xc0000065, 0x00004000, 0xcd4e2711, 0xc21defb0, 0xe725c506, 0x00004000, 0xc23710b1, 0xdfc6c8b5, 0x2cfad278,
                                         0x00004000, 0xf7633f6b, 0xeeee3daf, 0xe6c93ad3, 0x00004000, 0xdfc6374b, 0xc8501f8c, 0xc001ff37, 0x00004000, 0xcd1126c1, 0xc251eeee, 0xe83cc493, 0x00004000, 0xc21d1050, 0xe074c850, 0x2dcfd34e,
                                         0x00004000, 0xf6ff3f5d, 0xee2d3d78, 0xe5b53a59, 0x00004000, 0xdf6f3718, 0xc7ee1edc, 0xc008fe09, 0x00004000, 0xccd42671, 0xc288ee2d, 0xe955c426, 0x00004000, 0xc2040fee, 0xe124c7ee, 0x2e9fd428,
                                         0x00004000, 0xf69c3f4f, 0xed6c3d3f, 0xe4a339db, 0x00004000, 0xdf1936e5, 0xc78f1e2b, 0xc014fcdc, 0x00004000, 0xcc982620, 0xc2c1ed6c, 0xea70c3be, 0x00004000, 0xc1eb0f8d, 0xe1d5c78f, 0x2f6cd505,
                                         0x00004000, 0xf6393f40, 0xecac3d03, 0xe3943958, 0x00004000, 0xdec336b1, 0xc7311d79, 0xc025fbaf, 0x00004000, 0xcc5d25cf, 0xc2fdecac, 0xeb8dc35b, 0x00004000, 0xc1d30f2b, 0xe287c731, 0x3034d5e6,
                                         0x00004000, 0xf5d53f30, 0xebed3cc5, 0xe28738cf, 0x00004000, 0xde6d367d, 0xc6d51cc6, 0xc03cfa82, 0x00004000, 0xcc21257e, 0xc33bebed, 0xecacc2fd, 0x00004000, 0xc1bb0eca, 0xe33ac6d5, 0x30f9d6cb,
                                         0x00004000, 0xf5723f20, 0xeb2e3c85, 0xe17c3842, 0x00004000, 0xde183648, 0xc67c1c12, 0xc059f956, 0x00004000, 0xcbe7252c, 0xc37beb2e, 0xedccc2a5, 0x00004000, 0xc1a40e68, 0xe3eec67c, 0x31b9d7b4,
                                         0x00004000, 0xf50f3f0f, 0xea703c42, 0xe07437b0, 0x00004000, 0xddc33612, 0xc6251b5d, 0xc07bf82a, 0x00004000, 0xcbad24da, 0xc3beea70, 0xeeeec251, 0x00004000, 0xc18e0e06, 0xe4a3c625, 0x3274d8a0,
                                         0x00004000, 0xf4ac3efd, 0xe9b43bfd, 0xdf6f3718, 0x00004000, 0xdd6e35dc, 0xc5d01aa7, 0xc0a3f6ff, 0x00004000, 0xcb732488, 0xc403e9b4, 0xf012c204, 0x00004000, 0xc1780da4, 0xe559c5d0, 0x332cd98f,
                                         0x00004000, 0xf4493eeb, 0xe8f73bb6, 0xde6d367d, 0x00004000, 0xdd1935a5, 0xc57e19ef, 0xc0d0f5d5, 0x00004000, 0xcb3a2435, 0xc44ae8f7, 0xf136c1bb, 0x00004000, 0xc1630d41, 0xe611c57e, 0x33dfda82,
                                         0x00004000, 0xf3e63ed8, 0xe83c3b6d, 0xdd6e35dc, 0x00004000, 0xdcc5356e, 0xc52d1937, 0xc103f4ac, 0x00004000, 0xcb0123e2, 0xc493e83c, 0xf25cc178, 0x00004000, 0xc14f0cdf, 0xe6c9c52d, 0x348ddb78,
                                         0x00004000, 0xf3843ec5, 0xe7823b21, 0xdc723537, 0x00004000, 0xdc723537, 0xc4df187e, 0xc13bf384, 0x00004000, 0xcac9238e, 0xc4dfe782, 0xf384c13b, 0x00004000, 0xc13b0c7c, 0xe782c4df, 0x3537dc72,
                                         0x00004000, 0xf3213eb1, 0xe6c93ad3, 0xdb78348d, 0x00004000, 0xdc1e34ff, 0xc49317c4, 0xc178f25c, 0x00004000, 0xca92233b, 0xc52de6c9, 0xf4acc103, 0x00004000, 0xc1280c1a, 0xe83cc493, 0x35dcdd6e,
                                         0x00004000, 0xf2bf3e9d, 0xe6113a82, 0xda8233df, 0x00004000, 0xdbcb34c6, 0xc44a1709, 0xc1bbf136, 0x00004000, 0xca5b22e7, 0xc57ee611, 0xf5d5c0d0, 0x00004000, 0xc1150bb7, 0xe8f7c44a, 0x367dde6d,
                                         0x00004000, 0xf25c3e88, 0xe5593a30, 0xd98f332c, 0x00004000, 0xdb78348d, 0xc403164c, 0xc204f012, 0x00004000, 0xca242292, 0xc5d0e559, 0xf6ffc0a3, 0x00004000, 0xc1030b54, 0xe9b4c403, 0x3718df6f,
                                         0x00004000, 0xf1fa3e72, 0xe4a339db, 0xd8a03274, 0x00004000, 0xdb263453, 0xc3be1590, 0xc251eeee, 0x00004000, 0xc9ee223d, 0xc625e4a3, 0xf82ac07b, 0x00004000, 0xc0f10af1, 0xea70c3be, 0x37b0e074,
                                         0x00004000, 0xf1983e5c, 0xe3ee3984, 0xd7b431b9, 0x00004000, 0xdad43419, 0xc37b14d2, 0xc2a5edcc, 0x00004000, 0xc9b821e8, 0xc67ce3ee, 0xf956c059, 0x00004000, 0xc0e00a8e, 0xeb2ec37b, 0x3842e17c,
                                         0x00004000, 0xf1363e45, 0xe33a392b, 0xd6cb30f9, 0x00004000, 0xda8233df, 0xc33b1413, 0xc2fdecac, 0x00004000, 0xc9832193, 0xc6d5e33a, 0xfa82c03c, 0x00004000, 0xc0d00a2b, 0xebedc33b, 0x38cfe287,
                                         0x00004000, 0xf0d53e2d, 0xe28738cf, 0xd5e63034, 0x00004000, 0xda3133a3, 0xc2fd1354, 0xc35beb8d, 0x00004000, 0xc94f213d, 0xc731e287, 0xfbafc025, 0x00004000, 0xc0c009c7, 0xecacc2fd, 0x3958e394,
                                         0x00004000, 0xf0733e15, 0xe1d53871, 0xd5052f6c, 0x00004000, 0xd9e03368, 0xc2c11294, 0xc3beea70, 0x00004000, 0xc91b20e7, 0xc78fe1d5, 0xfcdcc014, 0x00004000, 0xc0b10964, 0xed6cc2c1, 0x39dbe4a3,
                                         0x00004000, 0xf0123dfc, 0xe1243812, 0xd4282e9f, 0x00004000, 0xd98f332c, 0xc28811d3, 0xc426e955, 0x00004000, 0xc8e82091, 0xc7eee124, 0xfe09c008, 0x00004000, 0xc0a30901, 0xee2dc288, 0x3a59e5b5,
                                         0x00004000, 0xefb03de3, 0xe07437b0, 0xd34e2dcf, 0x00004000, 0xd93f32ef, 0xc2511112, 0xc493e83c, 0x00004000, 0xc8b5203a, 0xc850e074, 0xff37c001, 0x00004000, 0xc095089d, 0xeeeec251, 0x3ad3e6c9,
                                         0x00004000, 0xef4f3dc9, 0xdfc6374b, 0xd2782cfa, 0x00004000, 0xd8ef32b2, 0xc21d1050, 0xc506e725, 0x00004000, 0xc8821fe3, 0xc8b5dfc6, 0x0065c000, 0x00004000, 0xc0880839, 0xefb0c21d, 0x3b47e7df,
                                         0x00004000, 0xeeee3daf, 0xdf1936e5, 0xd1a62c21, 0x00004000, 0xd8a03274, 0xc1eb0f8d, 0xc57ee611, 0x00004000, 0xc8501f8c, 0xc91bdf19, 0x0192c005, 0x00004000, 0xc07b07d6, 0xf073c1eb, 0x3bb6e8f7,
                                         0x00004000, 0xee8d3d93, 0xde6d367d, 0xd0d82b45, 0x00004000, 0xd8513236, 0xc1bb0eca, 0xc5fae4fe, 0x00004000, 0xc81f1f34, 0xc983de6d, 0x02c0c00f, 0x00004000, 0xc06f0772, 0xf136c1bb, 0x3c20ea12,
                                         0x00004000, 0xee2d3d78, 0xddc33612, 0xd00e2a65, 0x00004000, 0xd80231f8, 0xc18e0e06, 0xc67ce3ee, 0x00004000, 0xc7ee1edc, 0xc9eeddc3, 0x03edc01f, 0x00004000, 0xc064070e, 0xf1fac18e, 0x3c85eb2e,
                                         0x00004000, 0xedcc3d5b, 0xdd1935a5, 0xcf482981, 0x00004000, 0xd7b431b9, 0xc1630d41, 0xc703e2e0, 0x00004000, 0xc7be1e84, 0xca5bdd19, 0x051ac034, 0x00004000, 0xc05906aa, 0xf2bfc163, 0x3ce4ec4c,
                                         0x00004000, 0xed6c3d3f, 0xdc723537, 0xce87289a, 0x00004000, 0xd7663179, 0xc13b0c7c, 0xc78fe1d5, 0x00004000, 0xc78f1e2b, 0xcac9dc72, 0x0646c04f, 0x00004000, 0xc04f0646, 0xf384c13b, 0x3d3fed6c,
                                         0x00004000, 0xed0c3d21, 0xdbcb34c6, 0xcdca27af, 0x00004000, 0xd7193139, 0xc1150bb7, 0xc81fe0cc, 0x00004000, 0xc75f1dd3, 0xcb3adbcb, 0x0772c06f, 0x00004000, 0xc04505e2, 0xf449c115, 0x3d93ee8d,
                                         0x00004000, 0xecac3d03, 0xdb263453, 0xcd1126c1, 0x00004000, 0xd6cb30f9, 0xc0f10af1, 0xc8b5dfc6, 0x00004000, 0xc7311d79, 0xcbaddb26, 0x089dc095, 0x00004000, 0xc03c057e, 0xf50fc0f1, 0x3de3efb0,
                                         0x00004000, 0xec4c3ce4, 0xda8233df, 0xcc5d25cf, 0x00004000, 0xd67f30b8, 0xc0d00a2b, 0xc94fdec3, 0x00004000, 0xc7031d20, 0xcc21da82, 0x09c7c0c0, 0x00004000, 0xc034051a, 0xf5d5c0d0, 0x3e2df0d5,
                                         0x00004000, 0xebed3cc5, 0xd9e03368, 0xcbad24da, 0x00004000, 0xd6323076, 0xc0b10964, 0xc9eeddc3, 0x00004000, 0xc6d51cc6, 0xcc98d9e0, 0x0af1c0f1, 0x00004000, 0xc02c04b5, 0xf69cc0b1, 0x3e72f1fa,
                                         0x00004000, 0xeb8d3ca5, 0xd93f32ef, 0xcb0123e2, 0x00004000, 0xd5e63034, 0xc095089d, 0xca92dcc5, 0x00004000, 0xc6a81c6c, 0xcd11d93f, 0x0c1ac128, 0x00004000, 0xc0250451, 0xf763c095, 0x3eb1f321,
                                         0x00004000, 0xeb2e3c85, 0xd8a03274, 0xca5b22e7, 0x00004000, 0xd59b2ff2, 0xc07b07d6, 0xcb3adbcb, 0x00004000, 0xc67c1c12, 0xcd8cd8a0, 0x0d41c163, 0x00004000, 0xc01f03ed, 0xf82ac07b, 0x3eebf449,
                                         0x00004000, 0xeacf3c64, 0xd80231f8, 0xc9b821e8, 0x00004000, 0xd5502faf, 0xc064070e, 0xcbe7dad4, 0x00004000, 0xc6501bb8, 0xce08d802, 0x0e68c1a4, 0x00004000, 0xc0190388, 0xf8f2c064, 0x3f20f572,
                                         0x00004000, 0xea703c42, 0xd7663179, 0xc91b20e7, 0x00004000, 0xd5052f6c, 0xc04f0646, 0xcc98d9e0, 0x00004000, 0xc6251b5d, 0xce87d766, 0x0f8dc1eb, 0x00004000, 0xc0140324, 0xf9bac04f, 0x3f4ff69c,
                                         0x00004000, 0xea123c20, 0xd6cb30f9, 0xc8821fe3, 0x00004000, 0xd4bb2f28, 0xc03c057e, 0xcd4ed8ef, 0x00004000, 0xc5fa1b02, 0xcf07d6cb, 0x10b1c237, 0x00004000, 0xc00f02c0, 0xfa82c03c, 0x3f78f7c7,
                                         0x00004000, 0xe9b43bfd, 0xd6323076, 0xc7ee1edc, 0x00004000, 0xd4712ee4, 0xc02c04b5, 0xce08d802, 0x00004000, 0xc5d01aa7, 0xcf8ad632, 0x11d3c288, 0x00004000, 0xc00b025b, 0xfb4bc02c, 0x3f9cf8f2,
                                         0x00004000, 0xe9553bda, 0xd59b2ff2, 0xc75f1dd3, 0x00004000, 0xd4282e9f, 0xc01f03ed, 0xcec7d719, 0x00004000, 0xc5a71a4b, 0xd00ed59b, 0x12f4c2df, 0x00004000, 0xc00801f7, 0xfc13c01f, 0x3fbbfa1e,
                                         0x00004000, 0xe8f73bb6, 0xd5052f6c, 0xc6d51cc6, 0x00004000, 0xd3df2e5a, 0xc0140324, 0xcf8ad632, 0x00004000, 0xc57e19ef, 0xd094d505, 0x1413c33b, 0x00004000, 0xc0050192, 0xfcdcc014, 0x3fd4fb4b,
                                         0x00004000, 0xe89a3b92, 0xd4712ee4, 0xc6501bb8, 0x00004000, 0xd3962e15, 0xc00b025b, 0xd051d550, 0x00004000, 0xc5551993, 0xd11cd471, 0x1531c39c, 0x00004000, 0xc003012e, 0xfda5c00b, 0x3fe7fc78,
                                         0x00004000, 0xe83c3b6d, 0xd3df2e5a, 0xc5d01aa7, 0x00004000, 0xd34e2dcf, 0xc0050192, 0xd11cd471, 0x00004000, 0xc52d1937, 0xd1a6d3df, 0x164cc403, 0x00004000, 0xc00100c9, 0xfe6ec005, 0x3ff5fda5,
                                         0x00004000, 0xe7df3b47, 0xd34e2dcf, 0xc5551993, 0x00004000, 0xd3062d88, 0xc00100c9, 0xd1ebd396, 0x00004000, 0xc50618db, 0xd231d34e, 0x1766c46e, 0x00004000, 0xc0000065, 0xff37c001, 0x3ffdfed2};


VMEM_SECTION unsigned int ifft_bank_address_0[16] = {0x0, 0x10, 0x20, 0x30, 0x4, 0x14, 0x24, 0x34, 0x8, 0x18, 0x28, 0x38, 0xc, 0x1c, 0x2c, 0x3c};

VMEM_SECTION unsigned int ifft_bank_address_1[16] = {0};
VMEM_SECTION unsigned int ifft_permutation_address_1[16] = {VREG_PERM(0x0), VREG_PERM(0x3), VREG_PERM(0x6), VREG_PERM(0x9), VREG_PERM(0xd), VREG_PERM(0x0), VREG_PERM(0x3), VREG_PERM(0x6), VREG_PERM(0xa), VREG_PERM(0xd), VREG_PERM(0x0), VREG_PERM(0x3), VREG_PERM(0x7), VREG_PERM(0xa), VREG_PERM(0xd), VREG_PERM(0x0)};

VMEM_SECTION unsigned int ifft_bank_address_2[16] = {0x0, 0x1, 0x2, 0x3, 0x0, 0x1, 0x2, 0x3, 0x0, 0x1, 0x2, 0x3, 0x0, 0x1, 0x2, 0x3};

VMEM_SECTION unsigned int ifft_bank_address_3[16] = {0x0, 0x1, 0x2, 0x3, 0x4, 0x5, 0x6, 0x7, 0x8, 0x9, 0xa, 0xb, 0xc, 0xd, 0xe, 0xf};


VMEM_SECTION unsigned int ifft_permutation_address_3_LK9[16] =  {VREG_PERM(0x0), VREG_PERM(0x3), VREG_PERM(0x6), VREG_PERM(0x9), VREG_PERM(0xd), VREG_PERM(0x0), VREG_PERM(0x3), VREG_PERM(0x6), VREG_PERM(0xa), VREG_PERM(0xd), VREG_PERM(0x0), VREG_PERM(0x3), VREG_PERM(0x7), VREG_PERM(0xa), VREG_PERM(0xd), VREG_PERM(0x0)};


VMEM_SECTION unsigned int ifft_permutation_address_3_SK1[16] = {VREG_PERM(0x0), VREG_PERM(0x3), VREG_PERM(0x6), VREG_PERM(0x9), VREG_PERM(0xd), VREG_PERM(0x0), VREG_PERM(0x3), VREG_PERM(0x6), VREG_PERM(0xa), VREG_PERM(0xd), VREG_PERM(0x0), VREG_PERM(0x3), VREG_PERM(0x7), VREG_PERM(0xa), VREG_PERM(0xd), VREG_PERM(0x0)};

VMEM_SECTION unsigned int ifft_bank_address_4[16] = {0x0, 0x10, 0x20, 0x30, 0x4, 0x14, 0x24, 0x34, 0x8, 0x18, 0x28, 0x38, 0xc, 0x1c, 0x2c, 0x3c};

VMEM_SECTION unsigned int ifft1024_reverse_address_0[16] = {
  (VREG_PERM(0x0)|0x000), (VREG_PERM(0xe)|0x03f), (VREG_PERM(0xc)|0x03f), (VREG_PERM(0xa)|0x03f),
  (VREG_PERM(0x8)|0x03f), (VREG_PERM(0x6)|0x03f), (VREG_PERM(0x4)|0x03f), (VREG_PERM(0x2)|0x03f),
  (VREG_PERM(0x0)|0x03f), (VREG_PERM(0xe)|0x03f), (VREG_PERM(0xc)|0x03f), (VREG_PERM(0xa)|0x03f),
  (VREG_PERM(0x8)|0x03f), (VREG_PERM(0x6)|0x03f), (VREG_PERM(0x4)|0x03f), (VREG_PERM(0x2)|0x03f)
};

VMEM_SECTION unsigned int ifft1024_reverse_address_delta[16] = {
  (VREG_PERM(0x0)|0x03f), (VREG_PERM(0x0)|VREG_BADDR_MASK), (VREG_PERM(0x0)|VREG_BADDR_MASK), (VREG_PERM(0x0)|VREG_BADDR_MASK),
  (VREG_PERM(0x0)|VREG_BADDR_MASK), (VREG_PERM(0x0)|VREG_BADDR_MASK), (VREG_PERM(0x0)|VREG_BADDR_MASK), (VREG_PERM(0x0)|VREG_BADDR_MASK),
  (VREG_PERM(0x0)|VREG_BADDR_MASK), (VREG_PERM(0x0)|VREG_BADDR_MASK), (VREG_PERM(0x0)|VREG_BADDR_MASK), (VREG_PERM(0x0)|VREG_BADDR_MASK),
  (VREG_PERM(0x0)|VREG_BADDR_MASK), (VREG_PERM(0x0)|VREG_BADDR_MASK), (VREG_PERM(0x0)|VREG_BADDR_MASK), (VREG_PERM(0x0)|VREG_BADDR_MASK)
};

#ifdef RECORD_IFFT_1024_STAGE_TIMES
#define FFT1024_STAGE_COUNT 8
VMEM_SECTION unsigned int ifft1024_stage_cycles[16];
#define FFT1024_STAGE_TIMER_START() \
  CSR_READ(TIMER_VALUE, ifft1024_stage_start_clk)
#define FFT1024_STAGE_TIMER_END(index) do { \
  CSR_READ(TIMER_VALUE, ifft1024_stage_end_clk); \
  ifft1024_stage_cycles[index] = \
      ifft1024_stage_end_clk - ifft1024_stage_start_clk; \
  SET_REG(x3, 0xf1025100u | (index)); \
  SET_REG(x4, ifft1024_stage_cycles[index]); \
} while(0)
#else
#define FFT1024_STAGE_TIMER_START() do {} while(0)
#define FFT1024_STAGE_TIMER_END(index) do {} while(0)
#endif


// VMEM_SECTION unsigned int out_data_0[1024] = {0};



//this is a FFT schedule
typedef struct ifft1024_struct {
    // everything is in rows
  int cfg_location;
  int twddle_location_0;
  int twddle_location_1;
  int twddle_location_2;
  int twddle_location_3;
  int twddle_location_4;

  int bank_address_location_0;
  int bank_address_location_1;
  int permutation_address_location_1;
  int bank_address_location_2;
  int bank_address_location_3;
  int permutation_address_location_3_LK9;
  int permutation_address_location_3_SK1;
  int bank_address_location_4;

  int data_location;    // input
  int data_location_0;  // output
} ifft1024_t;

ifft1024_t get_ifft1024_plan( unsigned int input_row,
                            unsigned int output_row) {
  return (ifft1024_t) {
      VMEM_ROW_ADDRESS(config_word_cmul_rx4_0f),
      VMEM_ROW_ADDRESS(ifft_tw0),
      VMEM_ROW_ADDRESS(ifft_tw1),
      VMEM_ROW_ADDRESS(ifft_tw20),
      VMEM_ROW_ADDRESS(ifft_tw30),
      VMEM_ROW_ADDRESS(ifft_tw400),
      VMEM_ROW_ADDRESS(ifft_bank_address_0),
      VMEM_ROW_ADDRESS(ifft_bank_address_1),
      VMEM_ROW_ADDRESS(ifft_permutation_address_1),
      VMEM_ROW_ADDRESS(ifft_bank_address_2),
      VMEM_ROW_ADDRESS(ifft_bank_address_3),
      VMEM_ROW_ADDRESS(ifft_permutation_address_3_LK9),
      VMEM_ROW_ADDRESS(ifft_permutation_address_3_SK1),
      VMEM_ROW_ADDRESS(ifft_bank_address_4),
      input_row,
      output_row
  };
}




// forward declare
void ifft_loworder2skewoneplus_1024(int start_row, int num_row);
void ifft_reverse_loworder2skewoneplus_1024(int source_row,
                                            int destination_row);
int ifft_skewoneplus2loworder_1024(int start_row, int num_row);
int ifft_skewoneplus2loworder_1024_to(int start_row, int destination_row,
                                int num_row);
void ifft_reordering_1024_loworder2skewoneplus(int source_address, int destination_address, int bank_address_location_0);
void ifft1024_0(int data_location_0, int twddle_location_0);
void ifft1024_1(int data_location_0, int twddle_location_1, int permutation_address_location_1);
void ifft1024_2(int data_location_0, int twddle_location_2, int bank_address_location_2);
void ifft1024_3(int data_location_0, int twddle_location_3, int bank_address_location_3, int permutation_address_location_3_LK9, int permutation_address_location_3_SK1);
void ifft1024_4(int data_location_0, int twddle_location_4, int bank_address_location_4);





void ifft_1024_run_to(ifft1024_t* plan, int final_output_row)
{
  // register volatile unsigned int x3 asm("x3");

  int cfg_location = plan->cfg_location;
  int twddle_location_0 = plan->twddle_location_0;
  int twddle_location_1 = plan->twddle_location_1;
  int twddle_location_2 = plan->twddle_location_2;
  int twddle_location_3 = plan->twddle_location_3;
  int twddle_location_4 = plan->twddle_location_4;

  // // row index
  int bank_address_location_0 = plan->bank_address_location_0;
  int bank_address_location_1 = plan->bank_address_location_1;
  int permutation_address_location_1 = plan->permutation_address_location_1;
  int bank_address_location_2 = plan->bank_address_location_2;
  int bank_address_location_3 = plan->bank_address_location_3;
  int permutation_address_location_3_LK9 = plan->permutation_address_location_3_LK9;
  int permutation_address_location_3_SK1 = plan->permutation_address_location_3_SK1;
  int bank_address_location_4 = plan->bank_address_location_4;

  int data_location = plan->data_location;
  int data_location_0 = plan->data_location_0;


  //x3=0x11111111;

  unsigned int start_clk, end_clk;
#ifdef RECORD_IFFT_1024_STAGE_TIMES
  unsigned int ifft1024_stage_start_clk;
  unsigned int ifft1024_stage_end_clk;
#endif
  CSR_READ(TIMER_VALUE, start_clk);

  // reordering
  //report_test_results(__LINE__);
  FFT1024_STAGE_TIMER_START();
  ifft_reverse_loworder2skewoneplus_1024(
      data_location, data_location_0);
  FFT1024_STAGE_TIMER_END(0);
  // STALL(2);
  //report_test_results(__LINE__);
  FFT1024_STAGE_TIMER_START();
  ifft_reordering_1024_loworder2skewoneplus(
      data_location_0, data_location, bank_address_location_0);
  FFT1024_STAGE_TIMER_END(1);
  // STALL(2);

  //configuration word
  //report_test_results(__LINE__);
  FFT1024_STAGE_TIMER_START();
  MVXV_KNOP(V3, cfg_location);
  VNOP_LK14(V3);

  // flush config because we just loaded it.
  // We use V0 because the next function overwrites it.
  // FLUSH_CONFIG_WORD(V0);

  //report_test_results(__LINE__);
  ifft1024_0(data_location, twddle_location_0);
  FFT1024_STAGE_TIMER_END(2);
  // STALL(2);
  //report_test_results(__LINE__);
  FFT1024_STAGE_TIMER_START();
  ifft1024_1(data_location, twddle_location_1, permutation_address_location_1);
  FFT1024_STAGE_TIMER_END(3);
  // STALL(2);
  //report_test_results(__LINE__);
  FFT1024_STAGE_TIMER_START();
  ifft1024_2(data_location, twddle_location_2, bank_address_location_2);
  FFT1024_STAGE_TIMER_END(4);
  // STALL(2);
  //report_test_results(__LINE__);
  FFT1024_STAGE_TIMER_START();
  ifft1024_3(data_location, twddle_location_3, bank_address_location_3, permutation_address_location_3_LK9, permutation_address_location_3_SK1);
  FFT1024_STAGE_TIMER_END(5);
  // STALL(2);
  //report_test_results(__LINE__);
  FFT1024_STAGE_TIMER_START();
  ifft1024_4(data_location, twddle_location_4, bank_address_location_4);
  FFT1024_STAGE_TIMER_END(6);
  // STALL(2);
  //report_test_results(__LINE__);
  FFT1024_STAGE_TIMER_START();
  ifft_skewoneplus2loworder_1024_to(data_location, final_output_row, 64);
  FFT1024_STAGE_TIMER_END(7);
  // STALL(2);
  //report_test_results(__LINE__);
  CSR_READ(TIMER_VALUE, end_clk);

  //x3=0x22222222;


  *pass_fail_1 = (end_clk-start_clk);


}

void ifft_1024_run(ifft1024_t* plan)
{
  ifft_1024_run_to(plan, plan->data_location_0);
}



void ifft_reverse_loworder2skewoneplus_1024(int source_row,
                                            int destination_row)
{
  MVXV_KNOP(V6, VMEM_ROW_ADDRESS(ifft1024_reverse_address_0));
  VNOP_LK15(V6);
  MVK15V_KNOP(V0, 0);
  MVXV_KNOP(V6, source_row);
  ADD_KNOP(V0, V0, V6, 0);

  MVXV_KNOP(V6, VMEM_ROW_ADDRESS(ifft1024_reverse_address_delta));
  VNOP_LK15(V6);
  MVK15V_KNOP(V5, 0);
  MVXV_KNOP(V1, 1);
  MVXV_KNOP(V2, destination_row);
  MVXV_KNOP(V3, 1 - (1 << VREG_PERM_SHIFT));
  MVXV_KNOP(V4, 1 << VREG_PERM_SHIFT);

  ADD_LK13(V0, V0, V5, 0);
  SUB_LK13(V0, V0, V1, 0);
  SUB_LK13(V0, V0, V1, 0);
  SUB_LK13(V0, V0, V1, 0);

#define IFFT1024_REVERSE_LAYOUT_STEP() do { \
  SUB_LK13(V0, V0, V1, 0); \
  ADD_SK13(V2, V2, V3, 0); \
} while(0)
#define IFFT1024_REVERSE_LAYOUT_FOUR_STEPS() do { \
  IFFT1024_REVERSE_LAYOUT_STEP(); \
  IFFT1024_REVERSE_LAYOUT_STEP(); \
  IFFT1024_REVERSE_LAYOUT_STEP(); \
  IFFT1024_REVERSE_LAYOUT_STEP(); \
} while(0)
#define IFFT1024_REVERSE_LAYOUT_BLOCK() do { \
  IFFT1024_REVERSE_LAYOUT_FOUR_STEPS(); \
  IFFT1024_REVERSE_LAYOUT_FOUR_STEPS(); \
  IFFT1024_REVERSE_LAYOUT_FOUR_STEPS(); \
  IFFT1024_REVERSE_LAYOUT_FOUR_STEPS(); \
  SUB_KNOP(V2, V2, V4, 0); \
} while(0)

  IFFT1024_REVERSE_LAYOUT_BLOCK();
  IFFT1024_REVERSE_LAYOUT_BLOCK();
  IFFT1024_REVERSE_LAYOUT_BLOCK();
  IFFT1024_REVERSE_LAYOUT_FOUR_STEPS();
  IFFT1024_REVERSE_LAYOUT_FOUR_STEPS();
  IFFT1024_REVERSE_LAYOUT_STEP();
  IFFT1024_REVERSE_LAYOUT_STEP();
  IFFT1024_REVERSE_LAYOUT_STEP();
  VNOP_LK13(V0);
  ADD_SK13(V2, V2, V3, 0);

#undef IFFT1024_REVERSE_LAYOUT_BLOCK
#undef IFFT1024_REVERSE_LAYOUT_FOUR_STEPS
#undef IFFT1024_REVERSE_LAYOUT_STEP

  ADD_SK13(V2, V2, V3, 0);
  ADD_SK13(V2, V2, V3, 0);
  ADD_SK13(V2, V2, V3, 0);
  VNOP_SK13(V2);
}


void ifft_loworder2skewoneplus_1024(int start_row, int num_row)
{

  // register volatile unsigned int check_value asm("x3");
  int rs1;

  int block=num_row>>4;
  MVXV_KNOP(V0, (start_row));
  MVXV_KNOP(V1, 1);
  MV_KNOP(V2, V0, 0);
  MVXV_KNOP(V3, (1-(1<< VREG_PERM_SHIFT)));
  MVXV_KNOP(V4, ((1<< VREG_PERM_SHIFT)));



  // for(unsigned int index_block=0; index_block<block; index_block++)
  // {
  //   for(unsigned int index_row = 0; index_row<16; index_row++)
  //   {
  //     ADD_LK15(V0,V0, V1, 0);

  //     ADD_SK15(V2,V2, V3, 0);

  //   }

  //   SUB_KNOP(V2, V2, V4, 0);
  // }

  const int latency = 4;

  for(int index_row = 0; index_row<latency; index_row++)
    {

      ADD_LK13(V0,V0, V1, 0);

    }

    for(int index_block=0; index_block<3; index_block++)
    {

    for(int index_row = 0; index_row<16; index_row++)
    {
      ADD_LK13(V0,V0, V1, 0);

      ADD_SK13(V2,V2, V3, 0);
    }
    SUB_KNOP(V2, V2, V4, 0);
  }

   for(int index_row = 0; index_row<16-latency;index_row++)
    {
      ADD_LK13(V0,V0, V1, 0);
      ADD_SK13(V2,V2, V3, 0);

    }

    for(int index_row = 0; index_row<latency;index_row++)
    {
      ADD_SK13(V2,V2, V3, 0);

    }

  // for(unsigned int index_row = 0; index_row<num_row-16*block; index_row++)
  //   {
  //     ADD_LK15(V0,V0, V1, 0);

  //     ADD_SK15(V2,V2, V3, 0);

  //   }
}



int ifft_skewoneplus2loworder_1024_to(int start_row, int destination_row,
                                int num_row)
{

  // register volatile unsigned int check_value asm("x3");
  int rs1;

  int block=num_row>>4;
  MVXV_KNOP(V0, (start_row));
  MVXV_KNOP(V1, 1);
  MVXV_KNOP(V2, destination_row);
  MVXV_KNOP(V3, (+1+(1<< VREG_PERM_SHIFT)));
  MVXV_KNOP(V4, ((1<< VREG_PERM_SHIFT)));

  // for(unsigned int index_block=0; index_block<block; index_block++)
  // {
  //   for(unsigned int index_row = 0; index_row<16; index_row++)
  //   {
  //     ADD_LK15(V0,V0, V1, 0);

  //     ADD_SK15(V2,V2, V3, 0);

  //   }

  //   ADD_KNOP(V2, V2, V4, 0);
  // }

    const int latency = 4;

    for(int index_row = 0; index_row<latency; index_row++)
    {
      ADD_LK13(V0,V0, V1, 0);

    }

    for(int index_block=0; index_block<3; index_block++)
    {

    for(int index_row = 0; index_row<16; index_row++)
    {
      ADD_LK13(V0,V0, V1, 0);

      ADD_SK13(V2,V2, V3, 0);
    }
    ADD_KNOP(V2, V2, V4, 0);
  }

   for(int index_row = 0; index_row<16-latency;index_row++)
    {
      ADD_LK13(V0,V0, V1, 0);
      ADD_SK13(V2,V2, V3, 0);

    }

    for(int index_row = 0; index_row<latency;index_row++)
    {
      ADD_SK13(V2,V2, V3, 0);

    }






  // for(unsigned int index_row = 0; index_row<16; index_row++)
  //   {
  //     ADD_LK15(V0,V0, V1, 0);

  //     ADD_SK15(V2,V2, V3, 0);

  //   }

  return 1;
}

int ifft_skewoneplus2loworder_1024(int start_row, int num_row)
{
  return ifft_skewoneplus2loworder_1024_to(start_row, start_row, num_row);
}



void ifft_reordering_1024_loworder2skewoneplus(int source_address, int destination_address, int bank_address_location_0)
{

  MVXV_KNOP(V4, 0);
  MVXV_KNOP(V5, 1<< VREG_PERM_SHIFT);
  MVXV_KNOP(V2, 0);

  MVXV_KNOP(V6, bank_address_location_0);
  VNOP_LK15(V6);
  MVK15V_KNOP(V6,0);

  MVXV_KNOP(V3, source_address);
  MVXV_KNOP(V15, 4);



  // for(int index=0;index<64;index++)
  // {
  //   ADD_KNOP(V1, V3, V6, 0);
  //   ADD_KNOP(V1, V1, V4, 0);
  //   MVXV_LK15(V1, destination_address+index, V1);
  //   ADD_KNOP(V1, V1, V2, 0);

  //   MVXV_SK15(V1, 1, V1);

  //   ROL_KNOP(V6, V6, 0);
  //   ADD_KNOP(V6, V6, V1, 0);


  //   if(index%4==3)
  //   {
  //     SUB_KNOP(V6, V6, V15, 0);
  //   }

  //   if(index%16==15)
  //   {
  //     ROL_KNOP(V6, V6, 0);

  //     MVXV_KNOP(V4, ((index+1)>>4)<< VREG_PERM_SHIFT);
  //     MVXV_KNOP(V2, (16-((index+1)>>4))<< VREG_PERM_SHIFT);

  //   }
  //   else
  //   {
  //      ADD_KNOP(V4, V4, V5, 0);
  //      SUB_KNOP(V2, V2, V5, 0);
  //   }

  // }

  const int latency = 4;   //this value cannot change
  MVXV_KNOP(V8, 1);
  MVXV_KNOP(V9, destination_address);
  ADD_KNOP(V13, V9, V2, 0);
  MVXV_KNOP(V14, 1-(1<< VREG_PERM_SHIFT));

  ADD_KNOP(V6, V6, V3, 0);
  ADD_KNOP(V0, V0, V3, 0);

  ADD_KNOP(V1, V6, V4, 0);
  ADD_KNOP(V8, V8, V5, 0);

  for(int index_row = 0; index_row<latency; index_row++)
    {


      // ADD_KNOP(V1, V6, V4, 0);

      // ROL_LK15(V6, V1, V6, 0);

      // ADD_KNOP(V6, V6, V8, 0);

      // ADD_KNOP(V4, V4, V5, 0);

      ROL_LK13(V1, V1, V1, 0);

      ADD_KNOP(V1, V1, V8, 0);

    }

    // SUB_KNOP(V6, V6, V15, 0);
    SUB_KNOP(V1, V1, V15, 0);

    for(int index=0;index<3;index++)
    {

    for(int index_row = 0; index_row<4; index_row++)
    {

      // ADD_KNOP(V1, V6, V4, 0);

      // ROL_LK15(V6, V1, V6, 0);

      // ADD_KNOP(V6, V6, V8, 0);

      // ADD_KNOP(V4, V4, V5, 0);

      ROL_LK13(V1, V1, V1, 0);

      ADD_KNOP(V1, V1, V8, 0);

      // VNOP_SK15(V13);
      // ADD_KNOP(V13, V13, V14, 0);
      ADD_SK13(V13, V13, V14, 0);
     }

      // SUB_KNOP(V6, V6, V15, 0);
     SUB_KNOP(V1, V1, V15, 0);

      for(int index_row = 0; index_row<4; index_row++)
    {

      // ADD_KNOP(V1, V6, V4, 0);

      // ROL_LK15(V6, V1, V6, 0);

      // ADD_KNOP(V6, V6, V8, 0);

      // ADD_KNOP(V4, V4, V5, 0);

      ROL_LK13(V1, V1, V1, 0);

      ADD_KNOP(V1, V1, V8, 0);


      // VNOP_SK15(V13);
      // ADD_KNOP(V13, V13, V14, 0);
      ADD_SK13(V13, V13, V14, 0);
     }

      // SUB_KNOP(V6, V6, V15, 0);
     SUB_KNOP(V1, V1, V15, 0);

    for(int index_row = 0; index_row<4; index_row++)
    {

      // ADD_KNOP(V1, V6, V4, 0);

      // ROL_LK15(V6, V1, V6, 0);

      // ADD_KNOP(V6, V6, V8, 0);

      // ADD_KNOP(V4, V4, V5, 0);

      ROL_LK13(V1, V1, V1, 0);

      ADD_KNOP(V1, V1, V8, 0);



      // VNOP_SK15(V13);
      // ADD_KNOP(V13, V13, V14, 0);
      ADD_SK13(V13, V13, V14, 0);
     }

     // SUB_KNOP(V6, V6, V15, 0);

     // ROL_KNOP(V6, V6, 0);

     //  ADD_KNOP(V4, V4, V5, 0);

     SUB_KNOP(V1, V1, V15, 0);

     ROL_KNOP(V1, V1, 0);

      ADD_KNOP(V1, V1, V5, 0);


      for(int index_row = 0; index_row<latency; index_row++)
    {

      // ADD_KNOP(V1, V6, V4, 0);

      // ROL_LK15(V6, V1, V6, 0);

      // ADD_KNOP(V6, V6, V8, 0);

      // ADD_KNOP(V4, V4, V5, 0);

      ROL_LK13(V1, V1, V1, 0);

      ADD_KNOP(V1, V1, V8, 0);



      // VNOP_SK15(V13);
      // ADD_KNOP(V13, V13, V14, 0);
      ADD_SK13(V13, V13, V14, 0);
     }

     // SUB_KNOP(V6, V6, V15, 0);
     SUB_KNOP(V1, V1, V15, 0);


      SUB_KNOP(V13, V13, V5, 0);

    }

    for(int index_row = 0; index_row<4; index_row++)
    {

      // ADD_KNOP(V1, V6, V4, 0);
      // ROL_LK15(V6, V1, V6, 0);
      // ADD_KNOP(V6, V6, V8, 0);

      // ADD_KNOP(V4, V4, V5, 0);

      ROL_LK13(V1, V1, V1, 0);

      ADD_KNOP(V1, V1, V8, 0);


      // VNOP_SK15(V13);
      // ADD_KNOP(V13, V13, V14, 0);
      ADD_SK13(V13, V13, V14, 0);
     }

     // SUB_KNOP(V6, V6, V15, 0);
     SUB_KNOP(V1, V1, V15, 0);

     for(int index_row = 0; index_row<4; index_row++)
    {

      // ADD_KNOP(V1, V6, V4, 0);

      // ROL_LK15(V6, V1, V6, 0);

      // ADD_KNOP(V6, V6, V8, 0);

      // ADD_KNOP(V4, V4, V5, 0);

      ROL_LK13(V1, V1, V1, 0);

      ADD_KNOP(V1, V1, V8, 0);


      // VNOP_SK15(V13);
      // ADD_KNOP(V13, V13, V14, 0);
      ADD_SK13(V13, V13, V14, 0);
     }

     //SUB_KNOP(V6, V6, V15, 0);

     SUB_KNOP(V1, V1, V15, 0);

     for(int index_row = 0; index_row<4; index_row++)
    {

      // ADD_KNOP(V1, V6, V4, 0);

      // ROL_LK15(V6, V1, V6, 0);

      // ADD_KNOP(V6, V6, V8, 0);

      // ADD_KNOP(V4, V4, V5, 0);

      ROL_LK13(V1, V1, V1, 0);

      ADD_KNOP(V1, V1, V8, 0);


      // VNOP_SK15(V13);
      // ADD_KNOP(V13, V13, V14, 0);
      ADD_SK13(V13, V13, V14, 0);
     }

     SUB_KNOP(V6, V6, V15, 0);



    for(int index_row = 0; index_row<latency;index_row++)
    {
      VNOP_SK13(V13);
      ADD_KNOP(V13, V13, V14, 0);

      //ADD_SK15(V13, V13, V14, 0); //???????

    }

}

void ifft1024_0(int data_location_0, int twddle_location_0)
{
  //stage 0 --- 4
  MVXV_KNOP(V0, (data_location_0));
  MVXV_KNOP(V1, 1+(1<< VREG_PERM_SHIFT));
  MV_KNOP(V2, V0, 0);
  MVXV_KNOP(V3, (1<< VREG_PERM_SHIFT));
  MVXV_KNOP(V4, 0-(1<< VREG_PERM_SHIFT));
  MVXV_KNOP(V5, 1-(1<< VREG_PERM_SHIFT));
  MVXV_KNOP(V7, twddle_location_0);



  // for(unsigned int index_stage0=0; index_stage0<4; index_stage0++)
  // {
  //   for(unsigned int index = 0; index<16; index++)
  //   {

  //     VNOP_LK8(V7);
  //     ADD_LK9(V0,V0, V1, 0);
  //     ADD_SK1(V2, V2, V5, 0);
  //   }
  //   ADD_KNOP(V0, V0, V3, 0);
  //   ADD_KNOP(V2, V2, V4, 0);
  // }

  const int latency_0 = 4;
  for(int index = 0; index<latency_0; index++)
    {

      VNOP_LK8(V7);
      ADD_LK9(V0,V0, V1, 0);
      //report_test_results((index<<16)|__LINE__);
    }

    for(int index_stage0=0; index_stage0<3; index_stage0++)
    {
    for(int index = 0; index<(16-latency_0); index++)
    {
      VNOP_LK8(V7);
      ADD_LK9(V0,V0, V1, 0);
      ADD_SK1(V2, V2, V5, 0);
      //report_test_results((index_stage0<<24)|(index<<16)|__LINE__);
    }

    ADD_KNOP(V0, V0, V3, 0);


    for(int index_row = 0; index_row<(latency_0); index_row++)
    {
      VNOP_LK8(V7);
      ADD_LK9(V0,V0, V1, 0);
      ADD_SK1(V2, V2, V5, 0);
      //report_test_results((index_stage0<24)|(index_row<<16)|__LINE__);
    }

    ADD_KNOP(V2, V2, V4, 0);

  }

  for(int index_row = 0; index_row<(16-latency_0); index_row++)
    {
      VNOP_LK8(V7);
      ADD_LK9(V0,V0, V1, 0);
      ADD_SK1(V2, V2, V5, 0);
      //report_test_results((index_row<<16)|__LINE__);
    }

    for(int index_row = 0; index_row<latency_0;index_row++)
    {
      ADD_SK1(V2, V2, V5, 0);
      //report_test_results((index_row<<16)|__LINE__);
    }
}


void ifft1024_1(int data_location_0, int twddle_location_1, int permutation_address_location_1)
{

  //stage 1 --- 16

  MVXV_KNOP(V6, permutation_address_location_1);
  VNOP_LK15(V6);
  MVK15V_KNOP(V5, 0);
  MV_KNOP(V3, V5, 0);
  MVXV_KNOP(V4, 1<< VREG_PERM_SHIFT);

  MVXV_KNOP(V0,twddle_location_1);

  MVXV_KNOP(V8, data_location_0);
  MVXV_KNOP(V9, data_location_0);





  // for(int index=0;index<64;index++)
  // {

  //    MVXV_LK8(V1, data_location_0+index, V0);

  //    ADD_KNOP(V1, V1, V5, 0);
  //    MVXV_LK9(V2, data_location_0+index, V1);

  //    ADD_KNOP(V5, V5, V4, 0);

  //    ADD_KNOP(V2, V2, V3, 0);
  //    ROL_SK1(V3, V2, V3, 0);

  //    SUB_KNOP(V3, V3, V4, 0);

  //    if(index%16==15)
  //    {
  //     ADD_KNOP(V5, V5, V4, 0);

  //     ROL_KNOP(V3, V3, 0);
  //     SUB_KNOP(V3, V3, V4, 0);
  //    }

  // }

  const int latency_1 = 4;
  ADD_KNOP(V1, V8, V5, 0);
  MVXV_KNOP(V11, 1+(1<< VREG_PERM_SHIFT));
  ADD_KNOP(V2, V9, V3, 0);
  MVXV_KNOP(V10, 1-(1<< VREG_PERM_SHIFT));


  for(int index=0;index<latency_1;index++)
  {
    VNOP_LK8(V0);

    ADD_LK9(V1, V1, V11, 0);

  }

  for(int index_stage1=0;index_stage1<3;index_stage1++)
  {
    for(int index=0; index<16-latency_1; index++)
    {
     VNOP_LK8(V0);
     ADD_LK9(V1, V1, V11, 0);

     ROL_SK1(V2, V2, V2, 0);
     ADD_KNOP(V2, V2, V10, 0);

    }


    ADD_KNOP(V1, V1, V4, 0);

    for(int index=0; index<latency_1; index++)
    {
     VNOP_LK8(V0);

     ADD_LK9(V1, V1, V11, 0);

     ROL_SK1(V2, V2, V2, 0);
     ADD_KNOP(V2, V2, V10, 0);

    }

    ROL_KNOP(V2, V2, 0);
    SUB_KNOP(V2, V2, V4, 0);
  }

  for(int index=0;index<16-latency_1;index++)
  {

     VNOP_LK8(V0);

     ADD_LK9(V1, V1, V11, 0);

     ROL_SK1(V2, V2, V2, 0);
     ADD_KNOP(V2, V2, V10, 0);

  }

  for(int index=0;index<latency_1;index++)
  {
     ROL_SK1(V2, V2, V2, 0);
     ADD_KNOP(V2, V2, V10, 0);

  }


}

void ifft1024_2(int data_location_0, int twddle_location_2, int bank_address_location_2)
{
  //stage 2 --- 64

  MVXV_KNOP(V6, bank_address_location_2);
  VNOP_LK15(V6);
  MVK15V_KNOP(V0,0);
  MV_KNOP(V7, V0, 0);

  MVXV_KNOP(V4, 0);
  MVXV_KNOP(V5, 1<< VREG_PERM_SHIFT);
  MVXV_KNOP(V6, 0);

  // for(int index_stage2=0; index_stage2<16; index_stage2++)
  // {

  //   for(int index=0;index<4;index++)
  //   {
  //     MVXV_KNOP(V3, twddle_location_2+index); //twddle factor
  //     MVXV_LK8(V3, data_location_0+index_stage2*4, V3);
  //     ADD_KNOP(V2, V0, V3, 0);
  //     ADD_KNOP(V1, V2, V4, 0);
  //     VNOP_LK9(V1);
  //     ADD_KNOP(V1, V2, V6, 0);
  //     ROL_SK1(V0, V1, V0, 0);

  //     ADD_KNOP(V4, V4, V5, 0);
  //     SUB_KNOP(V6, V6, V5, 0);
  //   }

  //   if(index_stage2%4==3)
  //   {
  //     ROL_KNOP(V0, V0, 0);
  //     ADD_KNOP(V4, V4, V5, 0);
  //     SUB_KNOP(V6, V6, V5, 0);
  //   }

  // }


  const int latency_2=4;  //this number cannot change
  MVXV_KNOP(V10, twddle_location_2);
  MVXV_KNOP(V8, data_location_0);
  MVXV_KNOP(V9, 1);
  MVXV_KNOP(V11, 4);

  MVXV_KNOP(V12, data_location_0);

  ADD_KNOP(V13, V8, V0, 0);
  ADD_KNOP(V1, V13, V4, 0);

  ADD_KNOP(V14, V7, V12, 0);
  ADD_KNOP(V2, V14, V6, 0);

  for(int index=0; index<latency_2; index++)
  {
    ADD_LK8(V10, V10, V9, 0);
    ROL_LK9(V1, V1, V1, 0);
    ADD_KNOP(V1, V1, V5, 0);
  }
  ADD_KNOP(V1, V1, V11, 0);
  SUB_KNOP(V10, V10, V11, 0);

  for(int index_stage2=0;index_stage2<3; index_stage2++)
  {
    for(int index=0; index<4; index++)
    {
      ADD_LK8(V10, V10, V9, 0);
      ROL_LK9(V1, V1, V1, 0);
      ADD_KNOP(V1, V1, V5, 0);

      ROL_SK1(V2, V2, V2, 0);
      SUB_KNOP(V2, V2, V5, 0);
    }

     ADD_KNOP(V1, V1, V11, 0);
     ADD_KNOP(V2, V2, V11, 0);
     SUB_KNOP(V10, V10, V11, 0);

    for(int index=0; index<4; index++)
    {
      ADD_LK8(V10, V10, V9, 0);
      ROL_LK9(V1, V1, V1, 0);
      ADD_KNOP(V1, V1, V5, 0);

      ROL_SK1(V2, V2, V2, 0);
      SUB_KNOP(V2, V2, V5, 0);
    }
    ADD_KNOP(V1, V1, V11, 0);
    ADD_KNOP(V2, V2, V11, 0);
    SUB_KNOP(V10, V10, V11, 0);

    for(int index=0; index<4; index++)
    {
      ADD_LK8(V10, V10, V9, 0);
      ROL_LK9(V1, V1, V1, 0);
      ADD_KNOP(V1, V1, V5, 0);

      ROL_SK1(V2, V2, V2, 0);
      SUB_KNOP(V2, V2, V5, 0);
    }

     ADD_KNOP(V1, V1, V11, 0);
     ADD_KNOP(V2, V2, V11, 0);
     SUB_KNOP(V10, V10, V11, 0);

     ROL_KNOP(V1, V1, 0);
     ADD_KNOP(V1, V1, V5, 0);

    for(int index=0; index<latency_2; index++)
    {
      ADD_LK8(V10, V10, V9, 0);
      ROL_LK9(V1, V1, V1, 0);
      ADD_KNOP(V1, V1, V5, 0);

      ROL_SK1(V2, V2, V2, 0);
      SUB_KNOP(V2, V2, V5, 0);

    }
     ADD_KNOP(V1, V1, V11, 0);
     ADD_KNOP(V2, V2, V11, 0);
     SUB_KNOP(V10, V10, V11, 0);

     ROL_KNOP(V2, V2, 0);
     SUB_KNOP(V2, V2, V5, 0);
  }

 /////////////////////////////////////////////////

  for(int index=0; index<4; index++)
    {
      ADD_LK8(V10, V10, V9, 0);
      ROL_LK9(V1, V1, V1, 0);
      ADD_KNOP(V1, V1, V5, 0);

      ROL_SK1(V2, V2, V2, 0);
      SUB_KNOP(V2, V2, V5, 0);
    }


     ADD_KNOP(V1, V1, V11, 0);
     ADD_KNOP(V2, V2, V11, 0);
     SUB_KNOP(V10, V10, V11, 0);

    for(int index=0; index<4; index++)
    {
      ADD_LK8(V10, V10, V9, 0);
      ROL_LK9(V1, V1, V1, 0);
      ADD_KNOP(V1, V1, V5, 0);

      ROL_SK1(V2, V2, V2, 0);
      SUB_KNOP(V2, V2, V5, 0);
    }
     ADD_KNOP(V1, V1, V11, 0);
     ADD_KNOP(V2, V2, V11, 0);
     SUB_KNOP(V10, V10, V11, 0);

    for(int index=0; index<4; index++)
    {
      ADD_LK8(V10, V10, V9, 0);
      ROL_LK9(V1, V1, V1, 0);
      ADD_KNOP(V1, V1, V5, 0);

      ROL_SK1(V2, V2, V2, 0);
      SUB_KNOP(V2, V2, V5, 0);
    }

    ADD_KNOP(V1, V1, V11, 0);
    ADD_KNOP(V2, V2, V11, 0);
    SUB_KNOP(V10, V10, V11, 0);


  for(int index=0; index<latency_2; index++)
  {
      ROL_SK1(V2, V2, V2, 0);
      SUB_KNOP(V2, V2, V5, 0);
  }

}

void ifft1024_3(int data_location_0, int twddle_location_3, int bank_address_location_3, int permutation_address_location_3_LK9, int permutation_address_location_3_SK1)
{
  //stage 3 --- 256

  MVXV_KNOP(V6, bank_address_location_3);
  VNOP_LK15(V6);
  MVK15V_KNOP(V0,0);


  MVXV_KNOP(V4, permutation_address_location_3_LK9);
  VNOP_LK15(V4);
  MVK15V_KNOP(V4,0);

  MVXV_KNOP(V6, permutation_address_location_3_SK1);
  VNOP_LK15(V6);
  MVK15V_KNOP(V6,0);
  MV_KNOP(V7, V6, 0);

  MVXV_KNOP(V5, (1<< VREG_PERM_SHIFT));

  // for(int index_stage3=0; index_stage3<4; index_stage3++)

  // {
  //   for(int index=0;index<16;index++)
  //   {
  //     MVXV_KNOP(V3, twddle_location_3+index);
  //     MVXV_LK8(V3, data_location_0+index_stage3*16, V3);
  //     ADD_KNOP(V2, V0, V3, 0);
  //     ADD_KNOP(V1, V2, V4, 0);
  //     VNOP_LK9(V1);
  //     ADD_KNOP(V1, V2, V6, 0);
  //     VNOP_SK1(V1);

  //     ADD_KNOP(V4, V4, V5, 0);

  //     ROL_KNOP(V6, V6, 0);
  //     SUB_KNOP(V6, V6, V5, 0);

  //     ROL_KNOP(V0, V0, 0);

  //   }

  //   ROL_KNOP(V0, V0, 0);


  //   ADD_KNOP(V4, V4, V5, 0);

  //   ROL_KNOP(V7, V7, 0);
  //   SUB_KNOP(V7, V7, V5, 0);
  //   MV_KNOP(V6, V7, 0);

  // }

  const int latency_3 = 4;
  MV_KNOP(V2, V0, 0);
  MVXV_KNOP(V3, twddle_location_3);
  MV_KNOP(V8, V3, 0);
  MVXV_KNOP(V9, 1);
  MVXV_KNOP(V12, data_location_0);
  MV_KNOP(V10, V12, 0);
  MVXV_KNOP(V13, 16);

  ADD_KNOP(V14, V12, V0, 0);
  ADD_KNOP(V15, V2, V10, 0);

  for(int index=0; index<latency_3; index++)
  {

      ADD_LK8(V3, V3, V9, 0);
      ADD_KNOP(V1, V14, V4, 0);
      ROL_LK9(V14, V1, V14, 0);

      ADD_KNOP(V4, V4, V5, 0);

  }


  for(int index_stage3=0;index_stage3<3; index_stage3++)
  {
     for(int index=0; index<(16-latency_3); index++)
     {
        ADD_LK8(V3, V3, V9, 0);
        ADD_KNOP(V1, V14, V4, 0);
        ROL_LK9(V14, V1, V14, 0);

        ADD_KNOP(V4, V4, V5, 0);


        ADD_KNOP(V1, V15, V6, 0);
        ROL_SK1(V15, V1, V15, 0);

        ROL_KNOP(V6, V6, 0);
        SUB_KNOP(V6, V6, V5, 0);
     }

     ROL_KNOP(V14, V14, 0);
     ADD_KNOP(V4, V4, V5, 0);
     MV_KNOP(V3, V8, 0);
     ADD_KNOP(V14, V14, V13, 0);

     for(int index=0; index<latency_3; index++)
     {
        ADD_LK8(V3, V3, V9, 0);
        ADD_KNOP(V1, V14, V4, 0);
        ROL_LK9(V14, V1, V14, 0);

        ADD_KNOP(V4, V4, V5, 0);

        ADD_KNOP(V1, V15, V6, 0);
        ROL_SK1(V15, V1, V15, 0);

        ROL_KNOP(V6, V6, 0);
        SUB_KNOP(V6, V6, V5, 0);

     }

     ROL_KNOP(V15, V15, 0);

     ROL_KNOP(V7, V7, 0);
     SUB_KNOP(V7, V7, V5, 0);
     MV_KNOP(V6, V7, 0);
     ADD_KNOP(V15, V15, V13, 0);
  }

  for(int index=0; index<16-latency_3; index++)
     {
        ADD_LK8(V3, V3, V9, 0);
        ADD_KNOP(V1, V14, V4, 0);
        ROL_LK9(V14, V1, V14, 0);

        ADD_KNOP(V4, V4, V5, 0);

        ADD_KNOP(V1, V15, V6, 0);
        ROL_SK1(V15, V1, V15, 0);

        ROL_KNOP(V6, V6, 0);
        SUB_KNOP(V6, V6, V5, 0);



     }

  for(int index=0; index<latency_3; index++)
     {
        ADD_KNOP(V1, V15, V6, 0);
        ROL_SK1(V15, V1, V15, 0);

        ROL_KNOP(V6, V6, 0);
        SUB_KNOP(V6, V6, V5, 0);


     }
}


void ifft1024_4(int data_location_0, int twddle_location_4, int bank_address_location_4)
{
  // stage 4 --- 1024

  MVXV_KNOP(V6, bank_address_location_4);
  VNOP_LK15(V6);
  MVK15V_KNOP(V7,0);
  MVXV_KNOP(V3, data_location_0);
  ADD_KNOP(V0, V7, V3, 0);
  MV_KNOP(V2, V0, 0);

  MVXV_KNOP(V4, 0);
  MVXV_KNOP(V6, 0);

  MVXV_KNOP(V5, 1<< VREG_PERM_SHIFT);

  MVXV_KNOP(V9, twddle_location_4);
  MVXV_KNOP(V8, 1);



  // for(int index_stage4=0; index_stage4<4; index_stage4++)
  // {

  //   for(int index=0;index<16;index++)
  //   {

  //     //MVXV_KNOP(V3, twddle_location_41+index_stage4*16+index);
  //     ADD_LK8(V9, V9, V8, 0);
  //     ADD_KNOP(V1, V0, V4, 0);
  //     VNOP_LK9(V1);
  //     ADD_KNOP(V1, V0, V6, 0);
  //     ROL_SK1(V0, V1, V0, 0);

  //     //ROL_KNOP(V0, V0, 0);


  //     ADD_KNOP(V4, V4, V5, 0);
  //     SUB_KNOP(V6, V6, V5, 0);

  //   }

  //   ROL_KNOP(V0, V0, 0);
  //   ADD_KNOP(V0, V0, V8, 0);
  //   ADD_KNOP(V4, V4, V5, 0);
  //   SUB_KNOP(V6, V6, V5, 0);


  // }

  const int latency_4 = 4;
  ADD_KNOP(V1, V0, V4, 0);

  ADD_KNOP(V11, V2, V6, 0);

  for(int index=0;index<latency_4; index++)
  {
    ADD_LK8(V9, V9, V8, 0);
    ROL_LK9(V1, V1, V1, 0);
    ADD_KNOP(V1, V1, V5, 0);
  }

  for(int index_stage4=0; index_stage4<3; index_stage4++)
  {
    for(int index=0; index<16-latency_4; index++)
    {
      ADD_LK8(V9, V9, V8, 0);
      ROL_LK9(V1, V1, V1, 0);
      ADD_KNOP(V1, V1, V5, 0);

      // ADD_KNOP(V11, V2, V6, 0);
      // ROL_SK1(V2, V11, V2, 0);

      // SUB_KNOP(V6, V6, V5, 0);
      ROL_SK1(V11, V11, V11, 0);
      SUB_KNOP(V11, V11, V5, 0);

    }

    ROL_KNOP(V1, V1, 0);
    ADD_KNOP(V1, V1, V8, 0);
    ADD_KNOP(V1, V1, V5, 0);


    for(int index=0; index<latency_4; index++)
    {
      ADD_LK8(V9, V9, V8, 0);
      ROL_LK9(V1, V1, V1, 0);
      ADD_KNOP(V1, V1, V5, 0);

      // ADD_KNOP(V11, V2, V6, 0);
      // ROL_SK1(V2, V11, V2, 0);

      // SUB_KNOP(V6, V6, V5, 0);
      ROL_SK1(V11, V11, V11, 0);
      SUB_KNOP(V11, V11, V5, 0);

    }

    // ROL_KNOP(V2, V2, 0);
    // ADD_KNOP(V2, V2, V8, 0);
    // SUB_KNOP(V6, V6, V5, 0);
    ROL_KNOP(V11, V11, 0);
    ADD_KNOP(V11, V11, V8, 0);
    SUB_KNOP(V11, V11, V5, 0);
  }

  for(int index=0; index<16-latency_4; index++)
    {
      ADD_LK8(V9, V9, V8, 0);
      ROL_LK9(V1, V1, V1, 0);
      ADD_KNOP(V1, V1, V5, 0);

      // ADD_KNOP(V11, V2, V6, 0);
      // ROL_SK1(V2, V11, V2, 0);

      // SUB_KNOP(V6, V6, V5, 0);
      ROL_SK1(V11, V11, V11, 0);
      SUB_KNOP(V11, V11, V5, 0);

    }


    for(int index=0; index<latency_4; index++)
    {

      // ADD_KNOP(V11, V2, V6, 0);
      // ROL_SK1(V2, V11, V2, 0);

      // SUB_KNOP(V6, V6, V5, 0);
      ROL_SK1(V11, V11, V11, 0);
      SUB_KNOP(V11, V11, V5, 0);

    }
}


#endif
