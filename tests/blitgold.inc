// This file is part of OpenBGI (https://openbgi.net).
// SPDX-License-Identifier: GPL-2.0-only
//
// what the blitters draw, as a hash for each case: written by `test_blitgold print` (tests/blitgold.c)
	0x2ada318df0d9d7f1ull, // alpha copy rgb <- rgb, level 0x0
	0x84d69fdd7b1613acull, // alpha copy rgb <- argb, level 0x0
	0xa36a1c4e2ef2e605ull, // alpha copy argb <- rgb, level 0x0
	0x0bdf45a1c82ab18cull, // alpha copy argb <- argb, level 0x0
	0x2ada318df0d9d7f1ull, // blend rgb <- rgb, level 0x1
	0xe37cefb2b1a57f25ull, // blend rgb <- rgb, level 0x2
	0xdc6455b8e512e31eull, // blend rgb <- rgb, level 0x3f
	0x15abfd55322ee7b5ull, // blend rgb <- rgb, level 0x80
	0x465644b9df99ccc7ull, // blend rgb <- rgb, level 0x81
	0x4f5a299fd0bc03b9ull, // blend rgb <- rgb, level 0xfe
	0xfcd52df090357d79ull, // blend rgb <- rgb, level 0xff
	0x2c11c94096cd67b5ull, // blend rgb <- argb, level 0x1
	0x5a764c0701899407ull, // blend rgb <- argb, level 0x2
	0xa1335431837b9be2ull, // blend rgb <- argb, level 0x3f
	0x954066ec5553644full, // blend rgb <- argb, level 0x80
	0x72ed32c1875d24a9ull, // blend rgb <- argb, level 0x81
	0x05bdfe2f2c6a5ff0ull, // blend rgb <- argb, level 0xfe
	0x6aee09302afdac21ull, // blend rgb <- argb, level 0xff
	0xd965c10e6d10985dull, // blend argb <- rgb, level 0x1
	0x17fd6d8a3477c3e6ull, // blend argb <- rgb, level 0x2
	0x70168ad9c3e81c42ull, // blend argb <- rgb, level 0x3f
	0x42a9a06f0fb67de5ull, // blend argb <- rgb, level 0x80
	0x33f3a85fd7a75cabull, // blend argb <- rgb, level 0x81
	0xf2fd39895c60d15full, // blend argb <- rgb, level 0xfe
	0x7501673747efce84ull, // blend argb <- rgb, level 0xff
	0xfaa0d42004a50c22ull, // blend argb <- argb, level 0x1
	0xd4fd71bc5b832f59ull, // blend argb <- argb, level 0x2
	0xbbb6a049c0c49d49ull, // blend argb <- argb, level 0x3f
	0x2debb47dd15bfc16ull, // blend argb <- argb, level 0x80
	0x76003507c1964080ull, // blend argb <- argb, level 0x81
	0x77cac6b83718f2baull, // blend argb <- argb, level 0xfe
	0x6e32da55eec0b93dull, // blend argb <- argb, level 0xff
	0x2ada318df0d9d7f1ull, // over rgb <- rgb, level 0x1
	0xe37cefb2b1a57f25ull, // over rgb <- rgb, level 0x2
	0xdc6455b8e512e31eull, // over rgb <- rgb, level 0x3f
	0x15abfd55322ee7b5ull, // over rgb <- rgb, level 0x80
	0x465644b9df99ccc7ull, // over rgb <- rgb, level 0x81
	0x4f5a299fd0bc03b9ull, // over rgb <- rgb, level 0xfe
	0xfcd52df090357d79ull, // over rgb <- rgb, level 0xff
	0x2ada318df0d9d7f1ull, // over rgb <- argb, level 0x1
	0xe37cefb2b1a57f25ull, // over rgb <- argb, level 0x2
	0xdc6455b8e512e31eull, // over rgb <- argb, level 0x3f
	0x15abfd55322ee7b5ull, // over rgb <- argb, level 0x80
	0x465644b9df99ccc7ull, // over rgb <- argb, level 0x81
	0x4f5a299fd0bc03b9ull, // over rgb <- argb, level 0xfe
	0xfcd52df090357d79ull, // over rgb <- argb, level 0xff
	0x2ada318df0d9d7f1ull, // over argb <- rgb, level 0x1
	0xe37cefb2b1a57f25ull, // over argb <- rgb, level 0x2
	0xdc6455b8e512e31eull, // over argb <- rgb, level 0x3f
	0x15abfd55322ee7b5ull, // over argb <- rgb, level 0x80
	0x465644b9df99ccc7ull, // over argb <- rgb, level 0x81
	0x4f5a299fd0bc03b9ull, // over argb <- rgb, level 0xfe
	0xfcd52df090357d79ull, // over argb <- rgb, level 0xff
	0x2ada318df0d9d7f1ull, // over argb <- argb, level 0x1
	0xe37cefb2b1a57f25ull, // over argb <- argb, level 0x2
	0xdc6455b8e512e31eull, // over argb <- argb, level 0x3f
	0x15abfd55322ee7b5ull, // over argb <- argb, level 0x80
	0x465644b9df99ccc7ull, // over argb <- argb, level 0x81
	0x4f5a299fd0bc03b9ull, // over argb <- argb, level 0xfe
	0xfcd52df090357d79ull, // over argb <- argb, level 0xff
	0xf64997e12ccf2b24ull, // add rgb <- rgb, level 0x1
	0xfc97c882a708b5e4ull, // add rgb <- rgb, level 0x40
	0xd58220661d1dc1c8ull, // add rgb <- rgb, level 0x7f
	0x4a1c5184778176adull, // add rgb <- rgb, level 0x80
	0x474c9c5e81c91b29ull, // add rgb <- rgb, level 0xff
	0xdddf9fb1f0795c9bull, // add rgb <- rgb, level 0x100
	0x96afae5810452364ull, // add rgb <- rgb, level 0x101
	0xe74ff885a5be9255ull, // add rgb <- rgb, level 0x1c0
	0xf64997e12ccf2b24ull, // add rgb <- argb, level 0x1
	0xf8b246a904479fd1ull, // add rgb <- argb, level 0x40
	0x9d450a356357d5feull, // add rgb <- argb, level 0x7f
	0xf25bb88693c0309full, // add rgb <- argb, level 0x80
	0x0e70d1c71d67d88bull, // add rgb <- argb, level 0xff
	0xe5bbe8faca2052e2ull, // add rgb <- argb, level 0x100
	0x27f5b317d904a2d4ull, // add rgb <- argb, level 0x101
	0x459bb6f99e8a9c29ull, // add rgb <- argb, level 0x1c0
	0x72a56b7e9aec9da3ull, // add argb <- rgb, level 0x1
	0xc1b443a2ae7ccc99ull, // add argb <- rgb, level 0x40
	0xa2e6da18241e7a27ull, // add argb <- rgb, level 0x7f
	0x63da01377d387157ull, // add argb <- rgb, level 0x80
	0x48517479cee0bdc8ull, // add argb <- rgb, level 0xff
	0xa4a47fb185960180ull, // add argb <- rgb, level 0x100
	0x8d98b85c7548bde4ull, // add argb <- rgb, level 0x101
	0xa619a60e6fee6a34ull, // add argb <- rgb, level 0x1c0
	0xf64997e12ccf2b24ull, // add argb <- argb, level 0x1
	0xcb774b7073d61ab2ull, // add argb <- argb, level 0x40
	0x26f416f207d34d6dull, // add argb <- argb, level 0x7f
	0xa322971d8f8b3ff0ull, // add argb <- argb, level 0x80
	0xe9c9751007306801ull, // add argb <- argb, level 0xff
	0x9618dd386fa3a3c9ull, // add argb <- argb, level 0x100
	0xe443bb96a1910db7ull, // add argb <- argb, level 0x101
	0x1f2809dfbe3f60baull, // add argb <- argb, level 0x1c0
	0xf64997e12ccf2b24ull, // screen rgb <- rgb, level 0x1
	0xdf0525098b98191dull, // screen rgb <- rgb, level 0x40
	0x7823d5b8317a109full, // screen rgb <- rgb, level 0x7f
	0xc4a131c64acf47b1ull, // screen rgb <- rgb, level 0x80
	0x619786103e7ee855ull, // screen rgb <- rgb, level 0xff
	0x9c39d6df10d0bd9aull, // screen rgb <- rgb, level 0x100
	0xbfb81532f34cf553ull, // screen rgb <- rgb, level 0x101
	0x0c4fd204e3a49567ull, // screen rgb <- rgb, level 0x1c0
	0xf64997e12ccf2b24ull, // screen rgb <- argb, level 0x1
	0xa995a0eaa12c0917ull, // screen rgb <- argb, level 0x40
	0x2871d46ec3a92281ull, // screen rgb <- argb, level 0x7f
	0xe190e1651acc7e54ull, // screen rgb <- argb, level 0x80
	0x1f19503214cb24dcull, // screen rgb <- argb, level 0xff
	0xf46146562d67bf2aull, // screen rgb <- argb, level 0x100
	0x85da2eaca27ce206ull, // screen rgb <- argb, level 0x101
	0xc9086dc945e41d46ull, // screen rgb <- argb, level 0x1c0
	0xf64997e12ccf2b24ull, // screen argb <- rgb, level 0x1
	0x8ed0351a4b7e60d9ull, // screen argb <- rgb, level 0x40
	0xf2ae96fdfe514a7dull, // screen argb <- rgb, level 0x7f
	0xc0582f611b5c1b31ull, // screen argb <- rgb, level 0x80
	0x5d39f46fa9ce3938ull, // screen argb <- rgb, level 0xff
	0x05bdfe2f2c6a5ff0ull, // screen argb <- rgb, level 0x100
	0x6aee09302afdac21ull, // screen argb <- rgb, level 0x101
	0xd6bf4ff90e1bb7d5ull, // screen argb <- rgb, level 0x1c0
	0xf64997e12ccf2b24ull, // screen argb <- argb, level 0x1
	0x8ed0351a4b7e60d9ull, // screen argb <- argb, level 0x40
	0xf2ae96fdfe514a7dull, // screen argb <- argb, level 0x7f
	0xc0582f611b5c1b31ull, // screen argb <- argb, level 0x80
	0x5d39f46fa9ce3938ull, // screen argb <- argb, level 0xff
	0x05bdfe2f2c6a5ff0ull, // screen argb <- argb, level 0x100
	0x6aee09302afdac21ull, // screen argb <- argb, level 0x101
	0xd6bf4ff90e1bb7d5ull, // screen argb <- argb, level 0x1c0
	0x6a9e474db9c5cb49ull, // dim rgb <- rgb, level 0x1
	0x1f4a5a2b5e3e72b0ull, // dim rgb <- rgb, level 0x2
	0x0dc525e612094bd7ull, // dim rgb <- rgb, level 0x3f
	0xbcb742b506716035ull, // dim rgb <- rgb, level 0x80
	0x2d065c9b2d7f5b8aull, // dim rgb <- rgb, level 0x81
	0xef12fee91f0e50f9ull, // dim rgb <- rgb, level 0xfe
	0xf718f22467ca8833ull, // dim rgb <- rgb, level 0xff
	0x05afb8143840bfdcull, // dim rgb <- argb, level 0x1
	0x3500a3f6ee99e0d5ull, // dim rgb <- argb, level 0x2
	0xaefe6cc22f29c478ull, // dim rgb <- argb, level 0x3f
	0xee43d746306f3601ull, // dim rgb <- argb, level 0x80
	0xc7bd6354a77336adull, // dim rgb <- argb, level 0x81
	0x857faa6c5199cfb9ull, // dim rgb <- argb, level 0xfe
	0xd64aacc3b9f53b25ull, // dim rgb <- argb, level 0xff
	0xf64997e12ccf2b24ull, // dim argb <- rgb, level 0x1
	0x8ed0351a4b7e60d9ull, // dim argb <- rgb, level 0x2
	0xf2ae96fdfe514a7dull, // dim argb <- rgb, level 0x3f
	0xc0582f611b5c1b31ull, // dim argb <- rgb, level 0x80
	0x5d39f46fa9ce3938ull, // dim argb <- rgb, level 0x81
	0x05bdfe2f2c6a5ff0ull, // dim argb <- rgb, level 0xfe
	0x6aee09302afdac21ull, // dim argb <- rgb, level 0xff
	0x2dea78f222b6da41ull, // dim argb <- argb, level 0x1
	0xc9261718dbdde892ull, // dim argb <- argb, level 0x2
	0xb43f5c9f23726457ull, // dim argb <- argb, level 0x3f
	0x0505af006e27decbull, // dim argb <- argb, level 0x80
	0xcc3cca34fbdf4f2cull, // dim argb <- argb, level 0x81
	0x18108b814dd3047dull, // dim argb <- argb, level 0xfe
	0xc6b407efaca646f2ull, // dim argb <- argb, level 0xff
	0x385326f4264f20d0ull, // xform <- rgb, nearest, turn 0, level 0x0
	0xe058c9e9c02c0f29ull, // xform <- rgb, nearest, turn 0, level 0x1
	0x890f8b9d42f95283ull, // xform <- rgb, nearest, turn 0, level 0x80
	0x7788b193c75a3d99ull, // xform <- rgb, nearest, turn 0, level 0xff
	0x680c9c807358ee0bull, // xform <- rgb, nearest, turn 1, level 0x0
	0xa759e9c119758b56ull, // xform <- rgb, nearest, turn 1, level 0x1
	0x1199ba7a629e1599ull, // xform <- rgb, nearest, turn 1, level 0x80
	0x49569a914eb5d029ull, // xform <- rgb, nearest, turn 1, level 0xff
	0xc8b60ae94018d4daull, // xform <- rgb, nearest, turn 2, level 0x0
	0x834b0cb6017833b3ull, // xform <- rgb, nearest, turn 2, level 0x1
	0x5f1f0b6f8a48d956ull, // xform <- rgb, nearest, turn 2, level 0x80
	0xbb327709b62b39d5ull, // xform <- rgb, nearest, turn 2, level 0xff
	0xe44a1b99e8812a0dull, // xform <- rgb, nearest, turn 3, level 0x0
	0x12121575f56faaaeull, // xform <- rgb, nearest, turn 3, level 0x1
	0x451e6336a3dfd977ull, // xform <- rgb, nearest, turn 3, level 0x80
	0xc08dc7fda703293aull, // xform <- rgb, nearest, turn 3, level 0xff
	0xda6931a0cff2422bull, // xform <- rgb, nearest, turn 4, level 0x0
	0x229da1454bd2a21full, // xform <- rgb, nearest, turn 4, level 0x1
	0x22085451bade3565ull, // xform <- rgb, nearest, turn 4, level 0x80
	0x5bb5a6a3d7d6a234ull, // xform <- rgb, nearest, turn 4, level 0xff
	0x02180a305f876249ull, // xform <- rgb, nearest, turn 5, level 0x0
	0x009d6503723b2177ull, // xform <- rgb, nearest, turn 5, level 0x1
	0x1522870a17ca40d3ull, // xform <- rgb, nearest, turn 5, level 0x80
	0x67064068cd92ce19ull, // xform <- rgb, nearest, turn 5, level 0xff
	0x6a5506e83b5d302dull, // xform <- rgb, nearest, turn 6, level 0x0
	0xa87ae8092deda743ull, // xform <- rgb, nearest, turn 6, level 0x1
	0x86fc0afc62877551ull, // xform <- rgb, nearest, turn 6, level 0x80
	0x824c7d55f0ccc5b0ull, // xform <- rgb, nearest, turn 6, level 0xff
	0xf7474f7be635de08ull, // xform <- rgb, nearest, turn 7, level 0x0
	0x7328dc150a33096bull, // xform <- rgb, nearest, turn 7, level 0x1
	0x0f7ca819e899b6c2ull, // xform <- rgb, nearest, turn 7, level 0x80
	0x4eebf13ed8959af8ull, // xform <- rgb, nearest, turn 7, level 0xff
	0x385326f4264f20d0ull, // xform <- rgb, smooth, turn 0, level 0x0
	0xe058c9e9c02c0f29ull, // xform <- rgb, smooth, turn 0, level 0x1
	0x890f8b9d42f95283ull, // xform <- rgb, smooth, turn 0, level 0x80
	0x7788b193c75a3d99ull, // xform <- rgb, smooth, turn 0, level 0xff
	0x945821598e2bd0afull, // xform <- rgb, smooth, turn 1, level 0x0
	0x18e43030b0159ef7ull, // xform <- rgb, smooth, turn 1, level 0x1
	0xae1e742a1223b116ull, // xform <- rgb, smooth, turn 1, level 0x80
	0xc0d1b53d31e683f6ull, // xform <- rgb, smooth, turn 1, level 0xff
	0xb76463664a747aeeull, // xform <- rgb, smooth, turn 2, level 0x0
	0x10fb2d40ae398d61ull, // xform <- rgb, smooth, turn 2, level 0x1
	0xd05c392525d68a64ull, // xform <- rgb, smooth, turn 2, level 0x80
	0xcc84f37ee80a11afull, // xform <- rgb, smooth, turn 2, level 0xff
	0x27c0c47b91786f2bull, // xform <- rgb, smooth, turn 3, level 0x0
	0xcdca613cf071213dull, // xform <- rgb, smooth, turn 3, level 0x1
	0x2f69bcbf87bdce0eull, // xform <- rgb, smooth, turn 3, level 0x80
	0x6e84724b28e951a8ull, // xform <- rgb, smooth, turn 3, level 0xff
	0x6f406aefaaca9637ull, // xform <- rgb, smooth, turn 4, level 0x0
	0xeade2972ee2a1798ull, // xform <- rgb, smooth, turn 4, level 0x1
	0xb0b248f9cf5d8ed6ull, // xform <- rgb, smooth, turn 4, level 0x80
	0x90c5d713cbfd5640ull, // xform <- rgb, smooth, turn 4, level 0xff
	0xba620393a9f64370ull, // xform <- rgb, smooth, turn 5, level 0x0
	0x058c673353246640ull, // xform <- rgb, smooth, turn 5, level 0x1
	0x3a2e2cd9c3535902ull, // xform <- rgb, smooth, turn 5, level 0x80
	0x230e0eafcbe291fdull, // xform <- rgb, smooth, turn 5, level 0xff
	0x8072cf587b07dba0ull, // xform <- rgb, smooth, turn 6, level 0x0
	0x2b8aa0d66034d2a3ull, // xform <- rgb, smooth, turn 6, level 0x1
	0xbdc9f83f3c23dec2ull, // xform <- rgb, smooth, turn 6, level 0x80
	0xd25dd20d4205e01dull, // xform <- rgb, smooth, turn 6, level 0xff
	0x0fd954f20eedb4eaull, // xform <- rgb, smooth, turn 7, level 0x0
	0x21522abfc0732874ull, // xform <- rgb, smooth, turn 7, level 0x1
	0x323f06ef51f16fa4ull, // xform <- rgb, smooth, turn 7, level 0x80
	0xfa601545f513e757ull, // xform <- rgb, smooth, turn 7, level 0xff
	0x40fc32d5d424d01full, // xform <- argb, nearest, turn 0, level 0x0
	0xc2f18139cf29ad8full, // xform <- argb, nearest, turn 0, level 0x1
	0xb5eeb06f3848b144ull, // xform <- argb, nearest, turn 0, level 0x80
	0x1d9012a3928de3edull, // xform <- argb, nearest, turn 0, level 0xff
	0x3f5950b676163f8bull, // xform <- argb, nearest, turn 1, level 0x0
	0xf42b54e7816df8d2ull, // xform <- argb, nearest, turn 1, level 0x1
	0x496f93a221db4d9cull, // xform <- argb, nearest, turn 1, level 0x80
	0x496de27c127c2623ull, // xform <- argb, nearest, turn 1, level 0xff
	0x664239f5c6e2197aull, // xform <- argb, nearest, turn 2, level 0x0
	0x4704ca0dd4c9cffbull, // xform <- argb, nearest, turn 2, level 0x1
	0x1dd3547c6be2770aull, // xform <- argb, nearest, turn 2, level 0x80
	0x4b210c69acec6279ull, // xform <- argb, nearest, turn 2, level 0xff
	0xa5604075506a0346ull, // xform <- argb, nearest, turn 3, level 0x0
	0x67eb6985ed21c739ull, // xform <- argb, nearest, turn 3, level 0x1
	0x555e4765e37ed46dull, // xform <- argb, nearest, turn 3, level 0x80
	0x68c5d5d4696cb133ull, // xform <- argb, nearest, turn 3, level 0xff
	0xde6a1046d4aa56adull, // xform <- argb, nearest, turn 4, level 0x0
	0xa3d4fff7b4f977eeull, // xform <- argb, nearest, turn 4, level 0x1
	0xf233bf1790c5a1c4ull, // xform <- argb, nearest, turn 4, level 0x80
	0x6daedcf9f1f59595ull, // xform <- argb, nearest, turn 4, level 0xff
	0x53c88b0b9359da3dull, // xform <- argb, nearest, turn 5, level 0x0
	0xd7bdd36118b8d5f0ull, // xform <- argb, nearest, turn 5, level 0x1
	0x55ed5706135e6bcfull, // xform <- argb, nearest, turn 5, level 0x80
	0xdb618a92e94fb2bfull, // xform <- argb, nearest, turn 5, level 0xff
	0x6e475144146ab2b4ull, // xform <- argb, nearest, turn 6, level 0x0
	0x8a135da3dfa27647ull, // xform <- argb, nearest, turn 6, level 0x1
	0xb7e1530bf362639cull, // xform <- argb, nearest, turn 6, level 0x80
	0xf64997e12ccf2b24ull, // xform <- argb, nearest, turn 6, level 0xff
	0xe0a13aab66998c7eull, // xform <- argb, nearest, turn 7, level 0x0
	0x540ed1e9adc6cd4eull, // xform <- argb, nearest, turn 7, level 0x1
	0xae5fd9f7caad07fbull, // xform <- argb, nearest, turn 7, level 0x80
	0x8ed0351a4b7e60d9ull, // xform <- argb, nearest, turn 7, level 0xff
	0x40fc32d5d424d01full, // xform <- argb, smooth, turn 0, level 0x0
	0xc2f18139cf29ad8full, // xform <- argb, smooth, turn 0, level 0x1
	0xb5eeb06f3848b144ull, // xform <- argb, smooth, turn 0, level 0x80
	0x1d9012a3928de3edull, // xform <- argb, smooth, turn 0, level 0xff
	0x09225f12558ebc85ull, // xform <- argb, smooth, turn 1, level 0x0
	0x9d1c8217593c3f6eull, // xform <- argb, smooth, turn 1, level 0x1
	0x9a5a57c15f730cdaull, // xform <- argb, smooth, turn 1, level 0x80
	0x496de27c127c2623ull, // xform <- argb, smooth, turn 1, level 0xff
	0x6d2bb4853bb019e2ull, // xform <- argb, smooth, turn 2, level 0x0
	0x6d74fc3db0fa1221ull, // xform <- argb, smooth, turn 2, level 0x1
	0xef72615a284dc92aull, // xform <- argb, smooth, turn 2, level 0x80
	0x4b210c69acec6279ull, // xform <- argb, smooth, turn 2, level 0xff
	0x64b3e2b09cc5a254ull, // xform <- argb, smooth, turn 3, level 0x0
	0x613edd9d2da563e7ull, // xform <- argb, smooth, turn 3, level 0x1
	0x7947ff382ffdfd42ull, // xform <- argb, smooth, turn 3, level 0x80
	0x68c5d5d4696cb133ull, // xform <- argb, smooth, turn 3, level 0xff
	0x6cd83b145412e0adull, // xform <- argb, smooth, turn 4, level 0x0
	0x6313e8cd0a1930b4ull, // xform <- argb, smooth, turn 4, level 0x1
	0x4e74517a9adeef68ull, // xform <- argb, smooth, turn 4, level 0x80
	0x6daedcf9f1f59595ull, // xform <- argb, smooth, turn 4, level 0xff
	0x31bff872f8d81f21ull, // xform <- argb, smooth, turn 5, level 0x0
	0x70648f518548b903ull, // xform <- argb, smooth, turn 5, level 0x1
	0x518267dbf8808dbfull, // xform <- argb, smooth, turn 5, level 0x80
	0xdb618a92e94fb2bfull, // xform <- argb, smooth, turn 5, level 0xff
	0x03113d34c74127f2ull, // xform <- argb, smooth, turn 6, level 0x0
	0xf092b62e46b9ae92ull, // xform <- argb, smooth, turn 6, level 0x1
	0x780149b1c814eb39ull, // xform <- argb, smooth, turn 6, level 0x80
	0xf64997e12ccf2b24ull, // xform <- argb, smooth, turn 6, level 0xff
	0xfba080119782793full, // xform <- argb, smooth, turn 7, level 0x0
	0xc4fa0d68ad95dd12ull, // xform <- argb, smooth, turn 7, level 0x1
	0xe4670d8f7f0e5e37ull, // xform <- argb, smooth, turn 7, level 0x80
	0x8ed0351a4b7e60d9ull, // xform <- argb, smooth, turn 7, level 0xff
	0x385326f4264f20d0ull, // xform copy <- rgb, nearest, turn 0, level 0x0
	0xbb9588bdad825fa0ull, // xform copy <- rgb, nearest, turn 0, level 0x1
	0xf71f1ff126ad08d6ull, // xform copy <- rgb, nearest, turn 0, level 0x80
	0x05984eac5914f9eeull, // xform copy <- rgb, nearest, turn 0, level 0xff
	0x680c9c807358ee0bull, // xform copy <- rgb, nearest, turn 1, level 0x0
	0x8cfac4138cfc040dull, // xform copy <- rgb, nearest, turn 1, level 0x1
	0x8dbe752a334816a8ull, // xform copy <- rgb, nearest, turn 1, level 0x80
	0x376c66448f26881dull, // xform copy <- rgb, nearest, turn 1, level 0xff
	0xc8b60ae94018d4daull, // xform copy <- rgb, nearest, turn 2, level 0x0
	0x47b4f2503caeccdaull, // xform copy <- rgb, nearest, turn 2, level 0x1
	0xdc7e339671dfb9feull, // xform copy <- rgb, nearest, turn 2, level 0x80
	0xc552503438275199ull, // xform copy <- rgb, nearest, turn 2, level 0xff
	0xe44a1b99e8812a0dull, // xform copy <- rgb, nearest, turn 3, level 0x0
	0x1724bbe1f1e822edull, // xform copy <- rgb, nearest, turn 3, level 0x1
	0xb0f7312e0f8867ddull, // xform copy <- rgb, nearest, turn 3, level 0x80
	0xb8ca3914d0e0e1f8ull, // xform copy <- rgb, nearest, turn 3, level 0xff
	0xda6931a0cff2422bull, // xform copy <- rgb, nearest, turn 4, level 0x0
	0xba3c2f2a5951eae2ull, // xform copy <- rgb, nearest, turn 4, level 0x1
	0x3ae9a9fd7076fe63ull, // xform copy <- rgb, nearest, turn 4, level 0x80
	0xae3da72251e4a6a2ull, // xform copy <- rgb, nearest, turn 4, level 0xff
	0x02180a305f876249ull, // xform copy <- rgb, nearest, turn 5, level 0x0
	0x7cd9dad834ebddb2ull, // xform copy <- rgb, nearest, turn 5, level 0x1
	0xfe6c82bbc311aa9aull, // xform copy <- rgb, nearest, turn 5, level 0x80
	0x025f06df48961682ull, // xform copy <- rgb, nearest, turn 5, level 0xff
	0x6a5506e83b5d302dull, // xform copy <- rgb, nearest, turn 6, level 0x0
	0x4abb2a8dbd2b79a1ull, // xform copy <- rgb, nearest, turn 6, level 0x1
	0x396484ab7cb0a185ull, // xform copy <- rgb, nearest, turn 6, level 0x80
	0xf1ab61efc67c1104ull, // xform copy <- rgb, nearest, turn 6, level 0xff
	0xf7474f7be635de08ull, // xform copy <- rgb, nearest, turn 7, level 0x0
	0x0da603d69966d53eull, // xform copy <- rgb, nearest, turn 7, level 0x1
	0xafa14da38b1d2038ull, // xform copy <- rgb, nearest, turn 7, level 0x80
	0xaf1ec8c60c3df943ull, // xform copy <- rgb, nearest, turn 7, level 0xff
	0x385326f4264f20d0ull, // xform copy <- rgb, smooth, turn 0, level 0x0
	0xbb9588bdad825fa0ull, // xform copy <- rgb, smooth, turn 0, level 0x1
	0xf71f1ff126ad08d6ull, // xform copy <- rgb, smooth, turn 0, level 0x80
	0x05984eac5914f9eeull, // xform copy <- rgb, smooth, turn 0, level 0xff
	0x945821598e2bd0afull, // xform copy <- rgb, smooth, turn 1, level 0x0
	0x67c9715eadbd8cc1ull, // xform copy <- rgb, smooth, turn 1, level 0x1
	0xb66e849e38967fa4ull, // xform copy <- rgb, smooth, turn 1, level 0x80
	0x656e53579332724bull, // xform copy <- rgb, smooth, turn 1, level 0xff
	0xb76463664a747aeeull, // xform copy <- rgb, smooth, turn 2, level 0x0
	0x7b9017b0d949e1ccull, // xform copy <- rgb, smooth, turn 2, level 0x1
	0x8492be9565312ae3ull, // xform copy <- rgb, smooth, turn 2, level 0x80
	0xdcf02590b9ad773eull, // xform copy <- rgb, smooth, turn 2, level 0xff
	0x27c0c47b91786f2bull, // xform copy <- rgb, smooth, turn 3, level 0x0
	0xfd288bf1300d1fe4ull, // xform copy <- rgb, smooth, turn 3, level 0x1
	0x2f7f9bb15fb44df8ull, // xform copy <- rgb, smooth, turn 3, level 0x80
	0xb5ad55bdf49894a0ull, // xform copy <- rgb, smooth, turn 3, level 0xff
	0x6f406aefaaca9637ull, // xform copy <- rgb, smooth, turn 4, level 0x0
	0x7ffd94f465cfc14dull, // xform copy <- rgb, smooth, turn 4, level 0x1
	0x8b29f73b630d9a07ull, // xform copy <- rgb, smooth, turn 4, level 0x80
	0xa699008a8477d4d9ull, // xform copy <- rgb, smooth, turn 4, level 0xff
	0xba620393a9f64370ull, // xform copy <- rgb, smooth, turn 5, level 0x0
	0xe8de820501ead8e5ull, // xform copy <- rgb, smooth, turn 5, level 0x1
	0xe790c7b69db6c114ull, // xform copy <- rgb, smooth, turn 5, level 0x80
	0xedc46d14cbed4b7cull, // xform copy <- rgb, smooth, turn 5, level 0xff
	0x8072cf587b07dba0ull, // xform copy <- rgb, smooth, turn 6, level 0x0
	0x25d4682fc4fc7886ull, // xform copy <- rgb, smooth, turn 6, level 0x1
	0x525e55678b431855ull, // xform copy <- rgb, smooth, turn 6, level 0x80
	0x3e473a08da7d9a65ull, // xform copy <- rgb, smooth, turn 6, level 0xff
	0x0fd954f20eedb4eaull, // xform copy <- rgb, smooth, turn 7, level 0x0
	0xd249d4b80f99cc8bull, // xform copy <- rgb, smooth, turn 7, level 0x1
	0xaff8fd4d7dae89b8ull, // xform copy <- rgb, smooth, turn 7, level 0x80
	0xdad1c145fae4375aull, // xform copy <- rgb, smooth, turn 7, level 0xff
	0x385326f4264f20d0ull, // xform copy <- argb, nearest, turn 0, level 0x0
	0xbb9588bdad825fa0ull, // xform copy <- argb, nearest, turn 0, level 0x1
	0xf71f1ff126ad08d6ull, // xform copy <- argb, nearest, turn 0, level 0x80
	0x05984eac5914f9eeull, // xform copy <- argb, nearest, turn 0, level 0xff
	0x680c9c807358ee0bull, // xform copy <- argb, nearest, turn 1, level 0x0
	0x8cfac4138cfc040dull, // xform copy <- argb, nearest, turn 1, level 0x1
	0x8dbe752a334816a8ull, // xform copy <- argb, nearest, turn 1, level 0x80
	0x376c66448f26881dull, // xform copy <- argb, nearest, turn 1, level 0xff
	0xc8b60ae94018d4daull, // xform copy <- argb, nearest, turn 2, level 0x0
	0x47b4f2503caeccdaull, // xform copy <- argb, nearest, turn 2, level 0x1
	0xdc7e339671dfb9feull, // xform copy <- argb, nearest, turn 2, level 0x80
	0xc552503438275199ull, // xform copy <- argb, nearest, turn 2, level 0xff
	0xe44a1b99e8812a0dull, // xform copy <- argb, nearest, turn 3, level 0x0
	0x1724bbe1f1e822edull, // xform copy <- argb, nearest, turn 3, level 0x1
	0xb0f7312e0f8867ddull, // xform copy <- argb, nearest, turn 3, level 0x80
	0xb8ca3914d0e0e1f8ull, // xform copy <- argb, nearest, turn 3, level 0xff
	0xda6931a0cff2422bull, // xform copy <- argb, nearest, turn 4, level 0x0
	0xba3c2f2a5951eae2ull, // xform copy <- argb, nearest, turn 4, level 0x1
	0x3ae9a9fd7076fe63ull, // xform copy <- argb, nearest, turn 4, level 0x80
	0xae3da72251e4a6a2ull, // xform copy <- argb, nearest, turn 4, level 0xff
	0x02180a305f876249ull, // xform copy <- argb, nearest, turn 5, level 0x0
	0x7cd9dad834ebddb2ull, // xform copy <- argb, nearest, turn 5, level 0x1
	0xfe6c82bbc311aa9aull, // xform copy <- argb, nearest, turn 5, level 0x80
	0x025f06df48961682ull, // xform copy <- argb, nearest, turn 5, level 0xff
	0x6a5506e83b5d302dull, // xform copy <- argb, nearest, turn 6, level 0x0
	0x4abb2a8dbd2b79a1ull, // xform copy <- argb, nearest, turn 6, level 0x1
	0x396484ab7cb0a185ull, // xform copy <- argb, nearest, turn 6, level 0x80
	0xf1ab61efc67c1104ull, // xform copy <- argb, nearest, turn 6, level 0xff
	0xf7474f7be635de08ull, // xform copy <- argb, nearest, turn 7, level 0x0
	0x0da603d69966d53eull, // xform copy <- argb, nearest, turn 7, level 0x1
	0xafa14da38b1d2038ull, // xform copy <- argb, nearest, turn 7, level 0x80
	0xaf1ec8c60c3df943ull, // xform copy <- argb, nearest, turn 7, level 0xff
	0x385326f4264f20d0ull, // xform copy <- argb, smooth, turn 0, level 0x0
	0xbb9588bdad825fa0ull, // xform copy <- argb, smooth, turn 0, level 0x1
	0xf71f1ff126ad08d6ull, // xform copy <- argb, smooth, turn 0, level 0x80
	0x05984eac5914f9eeull, // xform copy <- argb, smooth, turn 0, level 0xff
	0x945821598e2bd0afull, // xform copy <- argb, smooth, turn 1, level 0x0
	0x67c9715eadbd8cc1ull, // xform copy <- argb, smooth, turn 1, level 0x1
	0xb66e849e38967fa4ull, // xform copy <- argb, smooth, turn 1, level 0x80
	0x656e53579332724bull, // xform copy <- argb, smooth, turn 1, level 0xff
	0xb76463664a747aeeull, // xform copy <- argb, smooth, turn 2, level 0x0
	0x7b9017b0d949e1ccull, // xform copy <- argb, smooth, turn 2, level 0x1
	0x8492be9565312ae3ull, // xform copy <- argb, smooth, turn 2, level 0x80
	0xdcf02590b9ad773eull, // xform copy <- argb, smooth, turn 2, level 0xff
	0x27c0c47b91786f2bull, // xform copy <- argb, smooth, turn 3, level 0x0
	0xfd288bf1300d1fe4ull, // xform copy <- argb, smooth, turn 3, level 0x1
	0x2f7f9bb15fb44df8ull, // xform copy <- argb, smooth, turn 3, level 0x80
	0xb5ad55bdf49894a0ull, // xform copy <- argb, smooth, turn 3, level 0xff
	0x6f406aefaaca9637ull, // xform copy <- argb, smooth, turn 4, level 0x0
	0x7ffd94f465cfc14dull, // xform copy <- argb, smooth, turn 4, level 0x1
	0x8b29f73b630d9a07ull, // xform copy <- argb, smooth, turn 4, level 0x80
	0xa699008a8477d4d9ull, // xform copy <- argb, smooth, turn 4, level 0xff
	0xba620393a9f64370ull, // xform copy <- argb, smooth, turn 5, level 0x0
	0xe8de820501ead8e5ull, // xform copy <- argb, smooth, turn 5, level 0x1
	0xe790c7b69db6c114ull, // xform copy <- argb, smooth, turn 5, level 0x80
	0xedc46d14cbed4b7cull, // xform copy <- argb, smooth, turn 5, level 0xff
	0x8072cf587b07dba0ull, // xform copy <- argb, smooth, turn 6, level 0x0
	0x25d4682fc4fc7886ull, // xform copy <- argb, smooth, turn 6, level 0x1
	0x525e55678b431855ull, // xform copy <- argb, smooth, turn 6, level 0x80
	0x3e473a08da7d9a65ull, // xform copy <- argb, smooth, turn 6, level 0xff
	0x0fd954f20eedb4eaull, // xform copy <- argb, smooth, turn 7, level 0x0
	0xd249d4b80f99cc8bull, // xform copy <- argb, smooth, turn 7, level 0x1
	0xaff8fd4d7dae89b8ull, // xform copy <- argb, smooth, turn 7, level 0x80
	0xdad1c145fae4375aull, // xform copy <- argb, smooth, turn 7, level 0xff
	0xf64997e12ccf2b24ull, // subtract rgb <- rgb, level 0x1
	0x8ed0351a4b7e60d9ull, // subtract rgb <- rgb, level 0x40
	0xf2ae96fdfe514a7dull, // subtract rgb <- rgb, level 0x7f
	0xc0582f611b5c1b31ull, // subtract rgb <- rgb, level 0x80
	0x5d39f46fa9ce3938ull, // subtract rgb <- rgb, level 0xff
	0x05bdfe2f2c6a5ff0ull, // subtract rgb <- rgb, level 0x100
	0x6aee09302afdac21ull, // subtract rgb <- rgb, level 0x101
	0xd6bf4ff90e1bb7d5ull, // subtract rgb <- rgb, level 0x1c0
	0xf64997e12ccf2b24ull, // subtract rgb <- argb, level 0x1
	0xe1576cebc4a3a21dull, // subtract rgb <- argb, level 0x40
	0xd413b8fddfde4607ull, // subtract rgb <- argb, level 0x7f
	0x36ef864449605fd6ull, // subtract rgb <- argb, level 0x80
	0xffebec56452762e6ull, // subtract rgb <- argb, level 0xff
	0x39cf8280c261f440ull, // subtract rgb <- argb, level 0x100
	0x2ba9f8372c1734ffull, // subtract rgb <- argb, level 0x101
	0x4cd059d92582f681ull, // subtract rgb <- argb, level 0x1c0
	0xf64997e12ccf2b24ull, // subtract argb <- rgb, level 0x1
	0x8ed0351a4b7e60d9ull, // subtract argb <- rgb, level 0x40
	0xf2ae96fdfe514a7dull, // subtract argb <- rgb, level 0x7f
	0xc0582f611b5c1b31ull, // subtract argb <- rgb, level 0x80
	0x5d39f46fa9ce3938ull, // subtract argb <- rgb, level 0xff
	0x05bdfe2f2c6a5ff0ull, // subtract argb <- rgb, level 0x100
	0x6aee09302afdac21ull, // subtract argb <- rgb, level 0x101
	0xd6bf4ff90e1bb7d5ull, // subtract argb <- rgb, level 0x1c0
	0xf64997e12ccf2b24ull, // subtract argb <- argb, level 0x1
	0x8ed0351a4b7e60d9ull, // subtract argb <- argb, level 0x40
	0xf2ae96fdfe514a7dull, // subtract argb <- argb, level 0x7f
	0xc0582f611b5c1b31ull, // subtract argb <- argb, level 0x80
	0x5d39f46fa9ce3938ull, // subtract argb <- argb, level 0xff
	0x05bdfe2f2c6a5ff0ull, // subtract argb <- argb, level 0x100
	0x6aee09302afdac21ull, // subtract argb <- argb, level 0x101
	0xd6bf4ff90e1bb7d5ull, // subtract argb <- argb, level 0x1c0
	0xf64997e12ccf2b24ull, // multiply rgb <- rgb, level 0x1
	0x96e683d0fd1b75aeull, // multiply rgb <- rgb, level 0x40
	0xeacd09ad6c6b8a39ull, // multiply rgb <- rgb, level 0x7f
	0x64a76d3eeb8dd5bfull, // multiply rgb <- rgb, level 0x80
	0x973ab271ac131a8dull, // multiply rgb <- rgb, level 0xff
	0x30bdc4bde5b72dedull, // multiply rgb <- rgb, level 0x100
	0x4f9c9b00f6f1f6ccull, // multiply rgb <- rgb, level 0x101
	0xcf3b09fc3a84bcb6ull, // multiply rgb <- rgb, level 0x1c0
	0xf64997e12ccf2b24ull, // multiply rgb <- argb, level 0x1
	0x35926e45a0c85eeaull, // multiply rgb <- argb, level 0x40
	0x52ba805ff8bcbc03ull, // multiply rgb <- argb, level 0x7f
	0x0cfb70ac3bc11be2ull, // multiply rgb <- argb, level 0x80
	0xbe7c52c116ec9002ull, // multiply rgb <- argb, level 0xff
	0xa3322045cb7d9b5eull, // multiply rgb <- argb, level 0x100
	0xfb9780d93521f297ull, // multiply rgb <- argb, level 0x101
	0xaf6704bd86ab61a6ull, // multiply rgb <- argb, level 0x1c0
	0xf64997e12ccf2b24ull, // multiply argb <- rgb, level 0x1
	0x8ed0351a4b7e60d9ull, // multiply argb <- rgb, level 0x40
	0xf2ae96fdfe514a7dull, // multiply argb <- rgb, level 0x7f
	0xc0582f611b5c1b31ull, // multiply argb <- rgb, level 0x80
	0x5d39f46fa9ce3938ull, // multiply argb <- rgb, level 0xff
	0x05bdfe2f2c6a5ff0ull, // multiply argb <- rgb, level 0x100
	0x6aee09302afdac21ull, // multiply argb <- rgb, level 0x101
	0xd6bf4ff90e1bb7d5ull, // multiply argb <- rgb, level 0x1c0
	0xf64997e12ccf2b24ull, // multiply argb <- argb, level 0x1
	0x8ed0351a4b7e60d9ull, // multiply argb <- argb, level 0x40
	0xf2ae96fdfe514a7dull, // multiply argb <- argb, level 0x7f
	0xc0582f611b5c1b31ull, // multiply argb <- argb, level 0x80
	0x5d39f46fa9ce3938ull, // multiply argb <- argb, level 0xff
	0x05bdfe2f2c6a5ff0ull, // multiply argb <- argb, level 0x100
	0x6aee09302afdac21ull, // multiply argb <- argb, level 0x101
	0xd6bf4ff90e1bb7d5ull, // multiply argb <- argb, level 0x1c0
	0xca96a708b96d01e8ull, // tint rgb <- rgb, level 0x0
	0x3e923a2ac875fb51ull, // tint rgb <- rgb, level 0x1
	0x42d4062b2e38087eull, // tint rgb <- rgb, level 0x40
	0xa6487d90abcc52e5ull, // tint rgb <- rgb, level 0x80
	0x6d2f4a48bff00d5eull, // tint rgb <- rgb, level 0xff
	0x6d1ce58712e419d3ull, // tint rgb <- rgb, level 0x100
	0x49f2fa15bd60f3b6ull, // tint rgb <- rgb, level 0x101
	0x50173ee4268d94e6ull, // tint rgb <- rgb, level 0xffffffff
	0xf64997e12ccf2b24ull, // tint rgb <- argb, level 0x0
	0x8ed0351a4b7e60d9ull, // tint rgb <- argb, level 0x1
	0xf2ae96fdfe514a7dull, // tint rgb <- argb, level 0x40
	0xc0582f611b5c1b31ull, // tint rgb <- argb, level 0x80
	0x5d39f46fa9ce3938ull, // tint rgb <- argb, level 0xff
	0x05bdfe2f2c6a5ff0ull, // tint rgb <- argb, level 0x100
	0x6aee09302afdac21ull, // tint rgb <- argb, level 0x101
	0xd6bf4ff90e1bb7d5ull, // tint rgb <- argb, level 0xffffffff
	0xf64997e12ccf2b24ull, // tint argb <- rgb, level 0x0
	0x8ed0351a4b7e60d9ull, // tint argb <- rgb, level 0x1
	0xf2ae96fdfe514a7dull, // tint argb <- rgb, level 0x40
	0xc0582f611b5c1b31ull, // tint argb <- rgb, level 0x80
	0x5d39f46fa9ce3938ull, // tint argb <- rgb, level 0xff
	0x05bdfe2f2c6a5ff0ull, // tint argb <- rgb, level 0x100
	0x6aee09302afdac21ull, // tint argb <- rgb, level 0x101
	0xd6bf4ff90e1bb7d5ull, // tint argb <- rgb, level 0xffffffff
	0xf64997e12ccf2b24ull, // tint argb <- argb, level 0x0
	0x8ed0351a4b7e60d9ull, // tint argb <- argb, level 0x1
	0xf2ae96fdfe514a7dull, // tint argb <- argb, level 0x40
	0xc0582f611b5c1b31ull, // tint argb <- argb, level 0x80
	0x5d39f46fa9ce3938ull, // tint argb <- argb, level 0xff
	0x05bdfe2f2c6a5ff0ull, // tint argb <- argb, level 0x100
	0x6aee09302afdac21ull, // tint argb <- argb, level 0x101
	0xd6bf4ff90e1bb7d5ull, // tint argb <- argb, level 0xffffffff
	0xca96a708b96d01e8ull, // tint with black rgb <- rgb, level 0x0
	0x3e923a2ac875fb51ull, // tint with black rgb <- rgb, level 0x1
	0x9a2c8c0dedb62866ull, // tint with black rgb <- rgb, level 0x40
	0xbcb742b506716035ull, // tint with black rgb <- rgb, level 0x80
	0xf718f22467ca8833ull, // tint with black rgb <- rgb, level 0xff
	0xf718f22467ca8833ull, // tint with black rgb <- rgb, level 0x100
	0x697fd30d5b7c9075ull, // tint with black rgb <- rgb, level 0x101
	0xe27b6ecbf44b5abdull, // tint with black rgb <- rgb, level 0xffffffff
	0xf64997e12ccf2b24ull, // tint with black rgb <- argb, level 0x0
	0x8ed0351a4b7e60d9ull, // tint with black rgb <- argb, level 0x1
	0xf2ae96fdfe514a7dull, // tint with black rgb <- argb, level 0x40
	0xc0582f611b5c1b31ull, // tint with black rgb <- argb, level 0x80
	0x5d39f46fa9ce3938ull, // tint with black rgb <- argb, level 0xff
	0x05bdfe2f2c6a5ff0ull, // tint with black rgb <- argb, level 0x100
	0x6aee09302afdac21ull, // tint with black rgb <- argb, level 0x101
	0xd6bf4ff90e1bb7d5ull, // tint with black rgb <- argb, level 0xffffffff
	0xf64997e12ccf2b24ull, // tint with black argb <- rgb, level 0x0
	0x8ed0351a4b7e60d9ull, // tint with black argb <- rgb, level 0x1
	0xf2ae96fdfe514a7dull, // tint with black argb <- rgb, level 0x40
	0xc0582f611b5c1b31ull, // tint with black argb <- rgb, level 0x80
	0x5d39f46fa9ce3938ull, // tint with black argb <- rgb, level 0xff
	0x05bdfe2f2c6a5ff0ull, // tint with black argb <- rgb, level 0x100
	0x6aee09302afdac21ull, // tint with black argb <- rgb, level 0x101
	0xd6bf4ff90e1bb7d5ull, // tint with black argb <- rgb, level 0xffffffff
	0xf64997e12ccf2b24ull, // tint with black argb <- argb, level 0x0
	0x8ed0351a4b7e60d9ull, // tint with black argb <- argb, level 0x1
	0xf2ae96fdfe514a7dull, // tint with black argb <- argb, level 0x40
	0xc0582f611b5c1b31ull, // tint with black argb <- argb, level 0x80
	0x5d39f46fa9ce3938ull, // tint with black argb <- argb, level 0xff
	0x05bdfe2f2c6a5ff0ull, // tint with black argb <- argb, level 0x100
	0x6aee09302afdac21ull, // tint with black argb <- argb, level 0x101
	0xd6bf4ff90e1bb7d5ull, // tint with black argb <- argb, level 0xffffffff
	0x7763c74e8e332241ull, // crossfade to, rgb, ratio 0x0
	0xcdd722a0c49aaef0ull, // crossfade to, rgb, ratio 0x1
	0xb6713edc7d8f1928ull, // crossfade to, rgb, ratio 0x40
	0xd1349933b58590fbull, // crossfade to, rgb, ratio 0x80
	0xd00a706a43fc6ab8ull, // crossfade to, rgb, ratio 0xc1
	0x2dca065e6581714bull, // crossfade to, rgb, ratio 0xff
	0x87bd05f99ec85ab0ull, // crossfade to, rgb, ratio 0x100
	0xfb4ac685a6204dcfull, // crossfade to, argb, ratio 0x0
	0x5bc2e482897b7e9aull, // crossfade to, argb, ratio 0x1
	0xdeea1bf7e1d5c4f3ull, // crossfade to, argb, ratio 0x40
	0x96f87c492d03586bull, // crossfade to, argb, ratio 0x80
	0x19b77942cb3db787ull, // crossfade to, argb, ratio 0xc1
	0x06cf5aee303923c8ull, // crossfade to, argb, ratio 0xff
	0x34499972f3ee51a0ull, // crossfade to, argb, ratio 0x100
	0xf967cbef34382b5cull, // gray wipe, mode 0, progress 0x1, level 0x0
	0xc4410fd7597ae468ull, // gray wipe, mode 0, progress 0x1, level 0x60
	0xb5f166504c82467bull, // gray wipe, mode 0, progress 0x1, level 0xff
	0x2dd6c81706dfd160ull, // gray wipe to, mode 0, progress 0x1
	0x2ac1ae29a24c4585ull, // gray wipe, mode 0, progress 0x40, level 0x0
	0x5960e6e8598eb042ull, // gray wipe, mode 0, progress 0x40, level 0x60
	0xb5f166504c82467bull, // gray wipe, mode 0, progress 0x40, level 0xff
	0xd834c0c73934e376ull, // gray wipe to, mode 0, progress 0x40
	0x1a3a3491b2862e0dull, // gray wipe, mode 0, progress 0x80, level 0x0
	0xea0b09688ab7fb3eull, // gray wipe, mode 0, progress 0x80, level 0x60
	0xb5f166504c82467bull, // gray wipe, mode 0, progress 0x80, level 0xff
	0x88d395b851274978ull, // gray wipe to, mode 0, progress 0x80
	0x5ca06780c1625998ull, // gray wipe, mode 0, progress 0xc0, level 0x0
	0x077bd7770c847988ull, // gray wipe, mode 0, progress 0xc0, level 0x60
	0xb5f166504c82467bull, // gray wipe, mode 0, progress 0xc0, level 0xff
	0x5145aaf07e4c1d1bull, // gray wipe to, mode 0, progress 0xc0
	0x3e2d0cfcce57ecbfull, // gray wipe, mode 0, progress 0xff, level 0x0
	0xddf04f3f95b84513ull, // gray wipe, mode 0, progress 0xff, level 0x60
	0xb5f166504c82467bull, // gray wipe, mode 0, progress 0xff, level 0xff
	0x0f69c8c83c249042ull, // gray wipe to, mode 0, progress 0xff
	0xc306555ce16740c2ull, // gray wipe, mode 1, progress 0x1, level 0x0
	0xc4410fd7597ae468ull, // gray wipe, mode 1, progress 0x1, level 0x60
	0xb5f166504c82467bull, // gray wipe, mode 1, progress 0x1, level 0xff
	0xcf62e47f30bec09dull, // gray wipe to, mode 1, progress 0x1
	0xcf894e6d2e5f6780ull, // gray wipe, mode 1, progress 0x40, level 0x0
	0x96f5c2716cfb201eull, // gray wipe, mode 1, progress 0x40, level 0x60
	0xb5f166504c82467bull, // gray wipe, mode 1, progress 0x40, level 0xff
	0x82dd5cad8e87ecfcull, // gray wipe to, mode 1, progress 0x40
	0x95b0a84c29230ed9ull, // gray wipe, mode 1, progress 0x80, level 0x0
	0x37aef3b6b8a31ea3ull, // gray wipe, mode 1, progress 0x80, level 0x60
	0xb5f166504c82467bull, // gray wipe, mode 1, progress 0x80, level 0xff
	0x8babd9c67a5114bcull, // gray wipe to, mode 1, progress 0x80
	0x5b26ef0380d8ac7bull, // gray wipe, mode 1, progress 0xc0, level 0x0
	0x8de99fb649c1ad02ull, // gray wipe, mode 1, progress 0xc0, level 0x60
	0xb5f166504c82467bull, // gray wipe, mode 1, progress 0xc0, level 0xff
	0x551ae483b7b1dad9ull, // gray wipe to, mode 1, progress 0xc0
	0x3affbbefe78127caull, // gray wipe, mode 1, progress 0xff, level 0x0
	0xec0acb47151b75e2ull, // gray wipe, mode 1, progress 0xff, level 0x60
	0xb5f166504c82467bull, // gray wipe, mode 1, progress 0xff, level 0xff
	0x127983a066bd8cc1ull, // gray wipe to, mode 1, progress 0xff
	0xa455e9762cae155cull, // gray wipe, mode 3, progress 0x1, level 0x0
	0x3748c25663f347b5ull, // gray wipe, mode 3, progress 0x1, level 0x60
	0xb5f166504c82467bull, // gray wipe, mode 3, progress 0x1, level 0xff
	0xa5c80658ea528e60ull, // gray wipe to, mode 3, progress 0x1
	0xd677e6495345d14full, // gray wipe, mode 3, progress 0x40, level 0x0
	0x5d771a59afb48329ull, // gray wipe, mode 3, progress 0x40, level 0x60
	0xb5f166504c82467bull, // gray wipe, mode 3, progress 0x40, level 0xff
	0xdae1861bbc0ea59eull, // gray wipe to, mode 3, progress 0x40
	0xcb28d3e4bf969788ull, // gray wipe, mode 3, progress 0x80, level 0x0
	0xcb308b6e76d39bf4ull, // gray wipe, mode 3, progress 0x80, level 0x60
	0xb5f166504c82467bull, // gray wipe, mode 3, progress 0x80, level 0xff
	0x11fb646d9fe0f82eull, // gray wipe to, mode 3, progress 0x80
	0x6e9b2d707d8484d1ull, // gray wipe, mode 3, progress 0xc0, level 0x0
	0x1ac6cc16bcef9e6aull, // gray wipe, mode 3, progress 0xc0, level 0x60
	0xb5f166504c82467bull, // gray wipe, mode 3, progress 0xc0, level 0xff
	0x506662ab03d0f2d2ull, // gray wipe to, mode 3, progress 0xc0
	0xf6400db194023425ull, // gray wipe, mode 3, progress 0xff, level 0x0
	0xe7e699af48339cadull, // gray wipe, mode 3, progress 0xff, level 0x60
	0xb5f166504c82467bull, // gray wipe, mode 3, progress 0xff, level 0xff
	0x183532ba3d3ee81dull, // gray wipe to, mode 3, progress 0xff
	0x9976d6f47ec807bdull, // gray wipe, mode 5, progress 0x1, level 0x0
	0x48708bbb9dc6d0a3ull, // gray wipe, mode 5, progress 0x1, level 0x60
	0xb5f166504c82467bull, // gray wipe, mode 5, progress 0x1, level 0xff
	0x8592ec07be0617e2ull, // gray wipe to, mode 5, progress 0x1
	0xc457cf5bd403c9d5ull, // gray wipe, mode 5, progress 0x40, level 0x0
	0xa0fb92a980bfbdafull, // gray wipe, mode 5, progress 0x40, level 0x60
	0xb5f166504c82467bull, // gray wipe, mode 5, progress 0x40, level 0xff
	0x0b43ccd1dfdf0739ull, // gray wipe to, mode 5, progress 0x40
	0xe000dabc25e0764bull, // gray wipe, mode 5, progress 0x80, level 0x0
	0x88551ead4ca216bcull, // gray wipe, mode 5, progress 0x80, level 0x60
	0xb5f166504c82467bull, // gray wipe, mode 5, progress 0x80, level 0xff
	0x709ffb92eda19efbull, // gray wipe to, mode 5, progress 0x80
	0x7f5286238a9fa327ull, // gray wipe, mode 5, progress 0xc0, level 0x0
	0x623a2f614f4096b5ull, // gray wipe, mode 5, progress 0xc0, level 0x60
	0xb5f166504c82467bull, // gray wipe, mode 5, progress 0xc0, level 0xff
	0x1efc988ad9509352ull, // gray wipe to, mode 5, progress 0xc0
	0xfa80be634c066f9aull, // gray wipe, mode 5, progress 0xff, level 0x0
	0xfd2b7533e96e0c58ull, // gray wipe, mode 5, progress 0xff, level 0x60
	0xb5f166504c82467bull, // gray wipe, mode 5, progress 0xff, level 0xff
	0x9189dc264a181f23ull, // gray wipe to, mode 5, progress 0xff
	0x7ba9889526cff2dfull, // masked, level 0x0
	0xfb2d13dd2dfb928dull, // masked, level 0x1
	0xa15ca89bc44dd697ull, // masked, level 0x80
	0x7a933edb46b1f0bdull, // masked, level 0xff
	0x3e68e66a213ad543ull, // colour through gray, rgb, colour c04020
	0x916a086890767060ull, // colour through gray, rgb, colour ffffff
	0x2acadfbbf7ef8961ull, // colour through gray, rgb, colour 000000
	0x30b2894e4309bb23ull, // colour through gray, argb, colour c04020
	0x9905a3fdc9c95ce3ull, // colour through gray, argb, colour ffffff
	0x6a426ba03d50d369ull, // colour through gray, argb, colour 000000
	0xe3b324014cb14a5cull, // through gray, param 0, level 0x0
	0xe3b324014cb14a5cull, // through gray screen, at 7 -3, param 0, level 0x100
	0x383e233b8a21fbb7ull, // through gray, param 0, level 0x1
	0x383e233b8a21fbb7ull, // through gray screen, at 7 -2, param 1, level 0xff
	0x46c9d8cc96da0609ull, // through gray, param 0, level 0x40
	0x98f9783ea7c74fcbull, // through gray screen, at 7 -1, param 0, level 0xc0
	0xfcc19695570017ffull, // through gray, param 0, level 0x80
	0xafcd559d678473c2ull, // through gray screen, at 7 0, param 1, level 0x80
	0xa739d449b8e9f5dcull, // through gray, param 0, level 0xc0
	0x476547be67d8d3a4ull, // through gray screen, at 7 1, param 0, level 0x40
	0xea8a9fefdeb0a312ull, // through gray, param 0, level 0xff
	0x24c2bb3f798e1473ull, // through gray screen, at 7 2, param 1, level 0x1
	0xf343ca96148e7f9dull, // through gray, param 0, level 0x100
	0xd86c30674dfa8b79ull, // through gray screen, at 7 3, param 0, level 0x0
	0x95febadd71580140ull, // through gray, param 1, level 0x0
	0x57258b3178b4a086ull, // through gray, param 1, level 0x1
	0xd32e2597b97d2b18ull, // through gray, param 1, level 0x40
	0x4afc3794815b7daeull, // through gray, param 1, level 0x80
	0xbc9acb4f43620415ull, // through gray, param 1, level 0xc0
	0xea8a9fefdeb0a312ull, // through gray, param 1, level 0xff
	0xf343ca96148e7f9dull, // through gray, param 1, level 0x100
	0x7ee0c2b1c3d8e14eull, // through gray, param 3, level 0x0
	0x3769ed3ebf8b875eull, // through gray, param 3, level 0x1
	0x6261dff72437fd04ull, // through gray, param 3, level 0x40
	0x28a79998e01cad4aull, // through gray, param 3, level 0x80
	0xe62eabacf7b4665aull, // through gray, param 3, level 0xc0
	0xea8a9fefdeb0a312ull, // through gray, param 3, level 0xff
	0xf343ca96148e7f9dull, // through gray, param 3, level 0x100
	0x4571eb21357b0ac6ull, // through gray, param 7, level 0x0
	0x4571eb21357b0ac6ull, // through gray screen, at 4 -3, param 7, level 0x100
	0xd85074d8f5ea9930ull, // through gray, param 7, level 0x1
	0xe558ea95a80064b3ull, // through gray screen, at 4 -2, param 8, level 0xff
	0xeea3823688e546f5ull, // through gray, param 7, level 0x40
	0x42e6a55400521cabull, // through gray screen, at 4 -1, param 7, level 0xc0
	0xaf85a81db376f656ull, // through gray, param 7, level 0x80
	0x2251e606ad3ed268ull, // through gray screen, at 4 0, param 8, level 0x80
	0xb6e25d2f1270ac29ull, // through gray, param 7, level 0xc0
	0x889d8e0f67aec31aull, // through gray screen, at 4 1, param 7, level 0x40
	0xea8a9fefdeb0a312ull, // through gray, param 7, level 0xff
	0x1c71a8bd534df7bdull, // through gray screen, at 4 2, param 8, level 0x1
	0xf343ca96148e7f9dull, // through gray, param 7, level 0x100
	0x14a3be5e053a21a7ull, // through gray screen, at 4 3, param 7, level 0x0
	0xa304d0f02bfb6531ull, // through gray, param 8, level 0x0
	0xa91076426356f165ull, // through gray, param 8, level 0x1
	0xc627694905487bc4ull, // through gray, param 8, level 0x40
	0x8f9eb17b8dc14bb4ull, // through gray, param 8, level 0x80
	0x17697eeaba54f63full, // through gray, param 8, level 0xc0
	0x6ac4a5a3521553c2ull, // through gray, param 8, level 0xff
	0xf343ca96148e7f9dull, // through gray, param 8, level 0x100
	0xb48492d66ac7f6f7ull, // through gray, param 10, level 0x0
	0x602358b081426c3cull, // through gray, param 10, level 0x1
	0x9ee5f38ed601420full, // through gray, param 10, level 0x40
	0x41df41fa6b2a11adull, // through gray, param 10, level 0x80
	0x6349d7387657582bull, // through gray, param 10, level 0xc0
	0xf4a4e8b095afa172ull, // through gray, param 10, level 0xff
	0xf343ca96148e7f9dull, // through gray, param 10, level 0x100
	0x6ec53a22d5833ab5ull, // through gray, param 15, level 0x0
	0x6ec53a22d5833ab5ull, // through gray screen, at 1 -3, param 15, level 0x100
	0x4e151a36b97c513dull, // through gray, param 15, level 0x1
	0xd8936402e18b8df9ull, // through gray screen, at 1 -2, param 16, level 0xff
	0xa7b0acdaa309ea55ull, // through gray, param 15, level 0x40
	0x6193a2719585a1f2ull, // through gray screen, at 1 -1, param 15, level 0xc0
	0xd2ab6d6599658d99ull, // through gray, param 15, level 0x80
	0xa9430d0e67498e92ull, // through gray screen, at 1 0, param 16, level 0x80
	0x17a92a4faffffcf4ull, // through gray, param 15, level 0xc0
	0xe6e8cf88d9652651ull, // through gray screen, at 1 1, param 15, level 0x40
	0xc1a52d553a06140full, // through gray, param 15, level 0xff
	0xa66009cbfd205709ull, // through gray screen, at 1 2, param 16, level 0x1
	0xf343ca96148e7f9dull, // through gray, param 15, level 0x100
	0x6bd657665abdb1a1ull, // through gray screen, at 1 3, param 15, level 0x0
	0x4ad87241afc1f158ull, // through gray, param 4, level 0x0
	0x16816f8f0c9c66baull, // through gray, param 4, level 0x1
	0x29533ea37b90f9b1ull, // through gray, param 4, level 0x40
	0x40566dc9691cf9bfull, // through gray, param 4, level 0x80
	0xe48846c5caa1a10bull, // through gray, param 4, level 0xc0
	0xea8a9fefdeb0a312ull, // through gray, param 4, level 0xff
	0xf343ca96148e7f9dull, // through gray, param 4, level 0x100
	0x160535985df7d8abull, // scaled copy, rgb, nearest, case 0
	0x1af12f6def66e431ull, // scaled copy, rgb, nearest, case 1
	0x0c9cb028c1018d6full, // scaled copy, rgb, nearest, case 2
	0xcf8990f92b5b1968ull, // scaled copy, rgb, nearest, case 3
	0x998202ec5ff8f9bcull, // scaled copy, rgb, nearest, case 4
	0xb86aec31640de6feull, // scaled copy, rgb, nearest, case 5
	0x54e386fd440fca69ull, // scaled copy, rgb, nearest, case 6
	0x3c6896fd34cfa6d9ull, // rotation, rgb, nearest, case 0
	0x261e87e3ede9ed17ull, // rotation, rgb, nearest, case 1
	0x65072d4cf63eb262ull, // rotation, rgb, nearest, case 2
	0x5218470099530e1bull, // rotation, rgb, nearest, case 3
	0x5ecfc8dd963b79fdull, // rotation, rgb, nearest, case 4
	0x3d2a8e815d44f20cull, // rotation, rgb, nearest, case 5
	0x6680391f183ba199ull, // rotation, rgb, nearest, case 6
	0x0e5b119597c01805ull, // rotation, rgb, nearest, case 7
	0x0b7a77b826341ee3ull, // scaled copy, rgb, smooth, case 0
	0xb893b117a380af19ull, // scaled copy, rgb, smooth, case 1
	0xda7dc0a329fcc05aull, // scaled copy, rgb, smooth, case 2
	0xdf8eb2be08dfa9d9ull, // scaled copy, rgb, smooth, case 3
	0x9ec622f48035cdc4ull, // scaled copy, rgb, smooth, case 4
	0x22cc3234cdbf85ebull, // scaled copy, rgb, smooth, case 5
	0xc9d16e792b68166eull, // scaled copy, rgb, smooth, case 6
	0x3c6896fd34cfa6d9ull, // rotation, rgb, smooth, case 0
	0xbff35dede5c0c185ull, // rotation, rgb, smooth, case 1
	0x60b8adede504f6f1ull, // rotation, rgb, smooth, case 2
	0x9168b38da3f4df85ull, // rotation, rgb, smooth, case 3
	0x0f7e40c565bbfdfbull, // rotation, rgb, smooth, case 4
	0xa25bb08c0265131bull, // rotation, rgb, smooth, case 5
	0x22406af8ed3a2042ull, // rotation, rgb, smooth, case 6
	0x42ac7111016a2ac1ull, // rotation, rgb, smooth, case 7
	0x160535985df7d8abull, // scaled copy, argb, nearest, case 0
	0x1af12f6def66e431ull, // scaled copy, argb, nearest, case 1
	0x0c9cb028c1018d6full, // scaled copy, argb, nearest, case 2
	0xcf8990f92b5b1968ull, // scaled copy, argb, nearest, case 3
	0x998202ec5ff8f9bcull, // scaled copy, argb, nearest, case 4
	0xb86aec31640de6feull, // scaled copy, argb, nearest, case 5
	0x54e386fd440fca69ull, // scaled copy, argb, nearest, case 6
	0x3c6896fd34cfa6d9ull, // rotation, argb, nearest, case 0
	0x261e87e3ede9ed17ull, // rotation, argb, nearest, case 1
	0x65072d4cf63eb262ull, // rotation, argb, nearest, case 2
	0x5218470099530e1bull, // rotation, argb, nearest, case 3
	0x5ecfc8dd963b79fdull, // rotation, argb, nearest, case 4
	0x3d2a8e815d44f20cull, // rotation, argb, nearest, case 5
	0x6680391f183ba199ull, // rotation, argb, nearest, case 6
	0x0e5b119597c01805ull, // rotation, argb, nearest, case 7
	0x0b7a77b826341ee3ull, // scaled copy, argb, smooth, case 0
	0xb893b117a380af19ull, // scaled copy, argb, smooth, case 1
	0xda7dc0a329fcc05aull, // scaled copy, argb, smooth, case 2
	0xdf8eb2be08dfa9d9ull, // scaled copy, argb, smooth, case 3
	0x9ec622f48035cdc4ull, // scaled copy, argb, smooth, case 4
	0x22cc3234cdbf85ebull, // scaled copy, argb, smooth, case 5
	0xc9d16e792b68166eull, // scaled copy, argb, smooth, case 6
	0x3c6896fd34cfa6d9ull, // rotation, argb, smooth, case 0
	0xbff35dede5c0c185ull, // rotation, argb, smooth, case 1
	0x60b8adede504f6f1ull, // rotation, argb, smooth, case 2
	0x9168b38da3f4df85ull, // rotation, argb, smooth, case 3
	0x0f7e40c565bbfdfbull, // rotation, argb, smooth, case 4
	0xa25bb08c0265131bull, // rotation, argb, smooth, case 5
	0x22406af8ed3a2042ull, // rotation, argb, smooth, case 6
	0x42ac7111016a2ac1ull, // rotation, argb, smooth, case 7
	0x6eb5ad8c2569ecb8ull, // scaled copy, wide, case 0
	0xb75182d7b34b6058ull, // scaled copy, wide, case 1
	0x81ccb4f93b6b9198ull, // scaled copy, wide, case 2
	0xf7233eb509685466ull, // scaled copy, wide, case 3
	0xcdb6a28377caeb3full, // overlay rgb <- rgb, level 0x1
	0xa170dfe1f701bf53ull, // overlay rgb <- rgb, level 0x2
	0x33b3b57d60706b87ull, // overlay rgb <- rgb, level 0x3f
	0xf05b732fde69cfe9ull, // overlay rgb <- rgb, level 0x80
	0x322269a4cfa7fb0dull, // overlay rgb <- rgb, level 0x81
	0x19d19dad0480eb32ull, // overlay rgb <- rgb, level 0xfe
	0x1828d06ee9180e89ull, // overlay rgb <- rgb, level 0xff
	0x8b9dad9fb77d66ceull, // overlay rgb <- rgb, level 0x100
	0x8b2d919b24b757c6ull, // overlay rgb <- rgb, level 0x140
	0xf64997e12ccf2b24ull, // overlay rgb <- argb, level 0x1
	0x8ed0351a4b7e60d9ull, // overlay rgb <- argb, level 0x2
	0x5cf5eed98ea1601full, // overlay rgb <- argb, level 0x3f
	0x094ff0a236bfa72dull, // overlay rgb <- argb, level 0x80
	0xf0ccee3ccac9ee07ull, // overlay rgb <- argb, level 0x81
	0x33990f8d649e6801ull, // overlay rgb <- argb, level 0xfe
	0xea54ecfa40454b31ull, // overlay rgb <- argb, level 0xff
	0xda867de3b88a2c41ull, // overlay rgb <- argb, level 0x100
	0xc991c214548938bcull, // overlay rgb <- argb, level 0x140
	0xf64997e12ccf2b24ull, // overlay argb <- rgb, level 0x1
	0x8ed0351a4b7e60d9ull, // overlay argb <- rgb, level 0x2
	0xf2ae96fdfe514a7dull, // overlay argb <- rgb, level 0x3f
	0xc0582f611b5c1b31ull, // overlay argb <- rgb, level 0x80
	0x5d39f46fa9ce3938ull, // overlay argb <- rgb, level 0x81
	0x05bdfe2f2c6a5ff0ull, // overlay argb <- rgb, level 0xfe
	0x6aee09302afdac21ull, // overlay argb <- rgb, level 0xff
	0xd6bf4ff90e1bb7d5ull, // overlay argb <- rgb, level 0x100
	0xf155d9018f0dcd1bull, // overlay argb <- rgb, level 0x140
	0xf64997e12ccf2b24ull, // overlay argb <- argb, level 0x1
	0x8ed0351a4b7e60d9ull, // overlay argb <- argb, level 0x2
	0xf2ae96fdfe514a7dull, // overlay argb <- argb, level 0x3f
	0xc0582f611b5c1b31ull, // overlay argb <- argb, level 0x80
	0x5d39f46fa9ce3938ull, // overlay argb <- argb, level 0x81
	0x05bdfe2f2c6a5ff0ull, // overlay argb <- argb, level 0xfe
	0x6aee09302afdac21ull, // overlay argb <- argb, level 0xff
	0xd6bf4ff90e1bb7d5ull, // overlay argb <- argb, level 0x100
	0xf155d9018f0dcd1bull, // overlay argb <- argb, level 0x140
	0x154df07656843281ull, // hard light rgb <- rgb, level 0x1
	0xb2b21db133b66d0eull, // hard light rgb <- rgb, level 0x2
	0x565c29d7d9559235ull, // hard light rgb <- rgb, level 0x3f
	0x8cc8909ff1853705ull, // hard light rgb <- rgb, level 0x80
	0xccab58b47b03d41cull, // hard light rgb <- rgb, level 0x81
	0x0e06cbc83e6b3d27ull, // hard light rgb <- rgb, level 0xfe
	0x1230807b093ec416ull, // hard light rgb <- rgb, level 0xff
	0xdd9cc6f38efd7968ull, // hard light rgb <- rgb, level 0x100
	0x34e32104d83f6f24ull, // hard light rgb <- rgb, level 0x140
	0xf64997e12ccf2b24ull, // hard light rgb <- argb, level 0x1
	0x8ed0351a4b7e60d9ull, // hard light rgb <- argb, level 0x2
	0x0d25740d48513796ull, // hard light rgb <- argb, level 0x3f
	0x4cb915b6ad0d4031ull, // hard light rgb <- argb, level 0x80
	0x35d8eede53452b46ull, // hard light rgb <- argb, level 0x81
	0x25a9859600ea364bull, // hard light rgb <- argb, level 0xfe
	0xaa41146f186d02f4ull, // hard light rgb <- argb, level 0xff
	0x76a735952ffdcb86ull, // hard light rgb <- argb, level 0x100
	0x9de479ea40b9a13dull, // hard light rgb <- argb, level 0x140
	0xf64997e12ccf2b24ull, // hard light argb <- rgb, level 0x1
	0x8ed0351a4b7e60d9ull, // hard light argb <- rgb, level 0x2
	0xf2ae96fdfe514a7dull, // hard light argb <- rgb, level 0x3f
	0xc0582f611b5c1b31ull, // hard light argb <- rgb, level 0x80
	0x5d39f46fa9ce3938ull, // hard light argb <- rgb, level 0x81
	0x05bdfe2f2c6a5ff0ull, // hard light argb <- rgb, level 0xfe
	0x6aee09302afdac21ull, // hard light argb <- rgb, level 0xff
	0xd6bf4ff90e1bb7d5ull, // hard light argb <- rgb, level 0x100
	0xf155d9018f0dcd1bull, // hard light argb <- rgb, level 0x140
	0xf64997e12ccf2b24ull, // hard light argb <- argb, level 0x1
	0x8ed0351a4b7e60d9ull, // hard light argb <- argb, level 0x2
	0xf2ae96fdfe514a7dull, // hard light argb <- argb, level 0x3f
	0xc0582f611b5c1b31ull, // hard light argb <- argb, level 0x80
	0x5d39f46fa9ce3938ull, // hard light argb <- argb, level 0x81
	0x05bdfe2f2c6a5ff0ull, // hard light argb <- argb, level 0xfe
	0x6aee09302afdac21ull, // hard light argb <- argb, level 0xff
	0xd6bf4ff90e1bb7d5ull, // hard light argb <- argb, level 0x100
	0xf155d9018f0dcd1bull, // hard light argb <- argb, level 0x140
	0x42c3515a274313b6ull, // filter 0, rgb, colour c04020, level 0x0
	0x2af016ff547cdc65ull, // filter 1, rgb, colour c04020, level 0x0
	0x42c3515a274313b6ull, // filter 2, rgb, colour c04020, level 0x0
	0x42c3515a274313b6ull, // filter 3, rgb, colour c04020, level 0x0
	0x42c3515a274313b6ull, // filter 4, rgb, colour c04020, level 0x0
	0xed74a8f46721df55ull, // filter 0, argb, colour c04020, level 0x0
	0x2af016ff547cdc65ull, // filter 1, argb, colour c04020, level 0x0
	0x42c3515a274313b6ull, // filter 2, argb, colour c04020, level 0x0
	0x42c3515a274313b6ull, // filter 3, argb, colour c04020, level 0x0
	0x42c3515a274313b6ull, // filter 4, argb, colour c04020, level 0x0
	0x21ecbdc04b491cdbull, // tint by gray, colour c04020, param 0, level 0x0
	0x70cc36738f38694bull, // filter 0, rgb, colour c04020, level 0x1
	0x1d9b532d1e48107bull, // filter 1, rgb, colour c04020, level 0x1
	0x70cc36738f38694bull, // filter 2, rgb, colour c04020, level 0x1
	0xd2b353700bac658aull, // filter 3, rgb, colour c04020, level 0x1
	0x70cc36738f38694bull, // filter 4, rgb, colour c04020, level 0x1
	0x99f435efa297d67full, // filter 0, argb, colour c04020, level 0x1
	0x1d9b532d1e48107bull, // filter 1, argb, colour c04020, level 0x1
	0x70cc36738f38694bull, // filter 2, argb, colour c04020, level 0x1
	0xd2b353700bac658aull, // filter 3, argb, colour c04020, level 0x1
	0x70cc36738f38694bull, // filter 4, argb, colour c04020, level 0x1
	0x78f5f7bca53d1b43ull, // tint by gray, colour c04020, param 1, level 0x1
	0x4079e48f35079bd8ull, // filter 0, rgb, colour c04020, level 0x7f
	0x63a0d64fd02e7099ull, // filter 1, rgb, colour c04020, level 0x7f
	0x807466921d55ea1cull, // filter 2, rgb, colour c04020, level 0x7f
	0xe2a31ad280107691ull, // filter 3, rgb, colour c04020, level 0x7f
	0x4079e48f35079bd8ull, // filter 4, rgb, colour c04020, level 0x7f
	0xe45e23fbce6cd87cull, // filter 0, argb, colour c04020, level 0x7f
	0x63a0d64fd02e7099ull, // filter 1, argb, colour c04020, level 0x7f
	0x807466921d55ea1cull, // filter 2, argb, colour c04020, level 0x7f
	0xe2a31ad280107691ull, // filter 3, argb, colour c04020, level 0x7f
	0x4079e48f35079bd8ull, // filter 4, argb, colour c04020, level 0x7f
	0x141bc99b4e97bbccull, // tint by gray, colour c04020, param 2, level 0x7f
	0x461e855b736854f2ull, // filter 0, rgb, colour c04020, level 0x80
	0xa03959a25ab2bc07ull, // filter 1, rgb, colour c04020, level 0x80
	0x919259e1b59c1dfcull, // filter 2, rgb, colour c04020, level 0x80
	0x11f19e292eb4664aull, // filter 3, rgb, colour c04020, level 0x80
	0x461e855b736854f2ull, // filter 4, rgb, colour c04020, level 0x80
	0xc77baa8f364acf6aull, // filter 0, argb, colour c04020, level 0x80
	0xa03959a25ab2bc07ull, // filter 1, argb, colour c04020, level 0x80
	0x919259e1b59c1dfcull, // filter 2, argb, colour c04020, level 0x80
	0x11f19e292eb4664aull, // filter 3, argb, colour c04020, level 0x80
	0x461e855b736854f2ull, // filter 4, argb, colour c04020, level 0x80
	0xdb03626de212b1fcull, // tint by gray, colour c04020, param 3, level 0x80
	0xbe575f198ff0c2caull, // filter 0, rgb, colour c04020, level 0xff
	0xa699e50a0d80f57bull, // filter 1, rgb, colour c04020, level 0xff
	0x979d95311ca4e628ull, // filter 2, rgb, colour c04020, level 0xff
	0x43f0a7990f6d6dbbull, // filter 3, rgb, colour c04020, level 0xff
	0xbe575f198ff0c2caull, // filter 4, rgb, colour c04020, level 0xff
	0x6c37193ee91acbeaull, // filter 0, argb, colour c04020, level 0xff
	0xa699e50a0d80f57bull, // filter 1, argb, colour c04020, level 0xff
	0x979d95311ca4e628ull, // filter 2, argb, colour c04020, level 0xff
	0x43f0a7990f6d6dbbull, // filter 3, argb, colour c04020, level 0xff
	0xbe575f198ff0c2caull, // filter 4, argb, colour c04020, level 0xff
	0x6d1ce58712e419d3ull, // tint by gray, colour c04020, param 4, level 0xff
	0x1bf328341da4b52bull, // filter 0, rgb, colour c04020, level 0x100
	0x94bbd837ab56ef49ull, // filter 1, rgb, colour c04020, level 0x100
	0x9bfeca44a02147d8ull, // filter 2, rgb, colour c04020, level 0x100
	0xdc7a33e17aab4f67ull, // filter 3, rgb, colour c04020, level 0x100
	0x1bf328341da4b52bull, // filter 4, rgb, colour c04020, level 0x100
	0x190dbdd7f6095b2dull, // filter 0, argb, colour c04020, level 0x100
	0x94bbd837ab56ef49ull, // filter 1, argb, colour c04020, level 0x100
	0x9bfeca44a02147d8ull, // filter 2, argb, colour c04020, level 0x100
	0xdc7a33e17aab4f67ull, // filter 3, argb, colour c04020, level 0x100
	0x1bf328341da4b52bull, // filter 4, argb, colour c04020, level 0x100
	0x6d1ce58712e419d3ull, // tint by gray, colour c04020, param 5, level 0x100
	0x5442586acf3711d3ull, // filter 0, rgb, colour ffffff, level 0x0
	0x54b3cc494832a58cull, // filter 1, rgb, colour ffffff, level 0x0
	0x5442586acf3711d3ull, // filter 2, rgb, colour ffffff, level 0x0
	0x5442586acf3711d3ull, // filter 3, rgb, colour ffffff, level 0x0
	0x5442586acf3711d3ull, // filter 4, rgb, colour ffffff, level 0x0
	0xed74a8f46721df55ull, // filter 0, argb, colour ffffff, level 0x0
	0x54b3cc494832a58cull, // filter 1, argb, colour ffffff, level 0x0
	0x5442586acf3711d3ull, // filter 2, argb, colour ffffff, level 0x0
	0x5442586acf3711d3ull, // filter 3, argb, colour ffffff, level 0x0
	0x5442586acf3711d3ull, // filter 4, argb, colour ffffff, level 0x0
	0x21ecbdc04b491cdbull, // tint by gray, colour ffffff, param 2, level 0x0
	0x9256702b986e5778ull, // filter 0, rgb, colour ffffff, level 0x1
	0x96050aaa3c28a83eull, // filter 1, rgb, colour ffffff, level 0x1
	0x9256702b986e5778ull, // filter 2, rgb, colour ffffff, level 0x1
	0x51191ddc2786a637ull, // filter 3, rgb, colour ffffff, level 0x1
	0x9256702b986e5778ull, // filter 4, rgb, colour ffffff, level 0x1
	0x99f435efa297d67full, // filter 0, argb, colour ffffff, level 0x1
	0x96050aaa3c28a83eull, // filter 1, argb, colour ffffff, level 0x1
	0x9256702b986e5778ull, // filter 2, argb, colour ffffff, level 0x1
	0x51191ddc2786a637ull, // filter 3, argb, colour ffffff, level 0x1
	0x9256702b986e5778ull, // filter 4, argb, colour ffffff, level 0x1
	0x291a2473eb2f8dd0ull, // tint by gray, colour ffffff, param 3, level 0x1
	0x1177917a968af321ull, // filter 0, rgb, colour ffffff, level 0x7f
	0x920d277cfca1e305ull, // filter 1, rgb, colour ffffff, level 0x7f
	0xb29a7476837e1aabull, // filter 2, rgb, colour ffffff, level 0x7f
	0x93f682d6fa76dbd0ull, // filter 3, rgb, colour ffffff, level 0x7f
	0x1177917a968af321ull, // filter 4, rgb, colour ffffff, level 0x7f
	0xe45e23fbce6cd87cull, // filter 0, argb, colour ffffff, level 0x7f
	0x920d277cfca1e305ull, // filter 1, argb, colour ffffff, level 0x7f
	0xb29a7476837e1aabull, // filter 2, argb, colour ffffff, level 0x7f
	0x93f682d6fa76dbd0ull, // filter 3, argb, colour ffffff, level 0x7f
	0x1177917a968af321ull, // filter 4, argb, colour ffffff, level 0x7f
	0x599fd3c6d46050f1ull, // tint by gray, colour ffffff, param 4, level 0x7f
	0x34768e0b1c0ba877ull, // filter 0, rgb, colour ffffff, level 0x80
	0xc1e69180e519ea3eull, // filter 1, rgb, colour ffffff, level 0x80
	0x0c2a664d9d2148d9ull, // filter 2, rgb, colour ffffff, level 0x80
	0xc9602464f3e004c8ull, // filter 3, rgb, colour ffffff, level 0x80
	0x34768e0b1c0ba877ull, // filter 4, rgb, colour ffffff, level 0x80
	0xc77baa8f364acf6aull, // filter 0, argb, colour ffffff, level 0x80
	0xc1e69180e519ea3eull, // filter 1, argb, colour ffffff, level 0x80
	0x0c2a664d9d2148d9ull, // filter 2, argb, colour ffffff, level 0x80
	0xc9602464f3e004c8ull, // filter 3, argb, colour ffffff, level 0x80
	0x34768e0b1c0ba877ull, // filter 4, argb, colour ffffff, level 0x80
	0xb6a4bbd7050f3829ull, // tint by gray, colour ffffff, param 5, level 0x80
	0x3d3c58bfbf54e37cull, // filter 0, rgb, colour ffffff, level 0xff
	0x5c2c19c335916063ull, // filter 1, rgb, colour ffffff, level 0xff
	0x132795ccda50d199ull, // filter 2, rgb, colour ffffff, level 0xff
	0xa6cc24a12e6afb9bull, // filter 3, rgb, colour ffffff, level 0xff
	0x3d3c58bfbf54e37cull, // filter 4, rgb, colour ffffff, level 0xff
	0x6c37193ee91acbeaull, // filter 0, argb, colour ffffff, level 0xff
	0x5c2c19c335916063ull, // filter 1, argb, colour ffffff, level 0xff
	0x132795ccda50d199ull, // filter 2, argb, colour ffffff, level 0xff
	0xa6cc24a12e6afb9bull, // filter 3, argb, colour ffffff, level 0xff
	0x3d3c58bfbf54e37cull, // filter 4, argb, colour ffffff, level 0xff
	0xd30bfd5ca44c343eull, // tint by gray, colour ffffff, param 6, level 0xff
	0x800161921f130e99ull, // filter 0, rgb, colour ffffff, level 0x100
	0x1956c5f146ce7857ull, // filter 1, rgb, colour ffffff, level 0x100
	0x781079046a16fe2bull, // filter 2, rgb, colour ffffff, level 0x100
	0x800161921f130e99ull, // filter 3, rgb, colour ffffff, level 0x100
	0x800161921f130e99ull, // filter 4, rgb, colour ffffff, level 0x100
	0x190dbdd7f6095b2dull, // filter 0, argb, colour ffffff, level 0x100
	0x1956c5f146ce7857ull, // filter 1, argb, colour ffffff, level 0x100
	0x781079046a16fe2bull, // filter 2, argb, colour ffffff, level 0x100
	0x800161921f130e99ull, // filter 3, argb, colour ffffff, level 0x100
	0x800161921f130e99ull, // filter 4, argb, colour ffffff, level 0x100
	0xd30bfd5ca44c343eull, // tint by gray, colour ffffff, param 7, level 0x100
	0x1c67dd459479373bull, // filter 0, rgb, colour 000000, level 0x0
	0x1c67dd459479373bull, // filter 1, rgb, colour 000000, level 0x0
	0xcb38a3abd5dc9911ull, // filter 2, rgb, colour 000000, level 0x0
	0xcb38a3abd5dc9911ull, // filter 3, rgb, colour 000000, level 0x0
	0xcb38a3abd5dc9911ull, // filter 4, rgb, colour 000000, level 0x0
	0xed74a8f46721df55ull, // filter 0, argb, colour 000000, level 0x0
	0x1c67dd459479373bull, // filter 1, argb, colour 000000, level 0x0
	0xcb38a3abd5dc9911ull, // filter 2, argb, colour 000000, level 0x0
	0xcb38a3abd5dc9911ull, // filter 3, argb, colour 000000, level 0x0
	0xcb38a3abd5dc9911ull, // filter 4, argb, colour 000000, level 0x0
	0x21ecbdc04b491cdbull, // tint by gray, colour 000000, param 4, level 0x0
	0x51478c1d54bac19full, // filter 0, rgb, colour 000000, level 0x1
	0x51478c1d54bac19full, // filter 1, rgb, colour 000000, level 0x1
	0x09bdd2f2f2a605ecull, // filter 2, rgb, colour 000000, level 0x1
	0x563aac7299636bcfull, // filter 3, rgb, colour 000000, level 0x1
	0x09bdd2f2f2a605ecull, // filter 4, rgb, colour 000000, level 0x1
	0x99f435efa297d67full, // filter 0, argb, colour 000000, level 0x1
	0x51478c1d54bac19full, // filter 1, argb, colour 000000, level 0x1
	0x09bdd2f2f2a605ecull, // filter 2, argb, colour 000000, level 0x1
	0x563aac7299636bcfull, // filter 3, argb, colour 000000, level 0x1
	0x09bdd2f2f2a605ecull, // filter 4, argb, colour 000000, level 0x1
	0xb1c776dde343c669ull, // tint by gray, colour 000000, param 5, level 0x1
	0xaeb18745d30346c0ull, // filter 0, rgb, colour 000000, level 0x7f
	0xaeb18745d30346c0ull, // filter 1, rgb, colour 000000, level 0x7f
	0x4984027e49db7176ull, // filter 2, rgb, colour 000000, level 0x7f
	0xe620aac0a77b7606ull, // filter 3, rgb, colour 000000, level 0x7f
	0x4984027e49db7176ull, // filter 4, rgb, colour 000000, level 0x7f
	0xe45e23fbce6cd87cull, // filter 0, argb, colour 000000, level 0x7f
	0xaeb18745d30346c0ull, // filter 1, argb, colour 000000, level 0x7f
	0x4984027e49db7176ull, // filter 2, argb, colour 000000, level 0x7f
	0xe620aac0a77b7606ull, // filter 3, argb, colour 000000, level 0x7f
	0x4984027e49db7176ull, // filter 4, argb, colour 000000, level 0x7f
	0x3268e1078de29c4eull, // tint by gray, colour 000000, param 6, level 0x7f
	0xf2a2317901eede23ull, // filter 0, rgb, colour 000000, level 0x80
	0xf2a2317901eede23ull, // filter 1, rgb, colour 000000, level 0x80
	0xab148af6ee9c0560ull, // filter 2, rgb, colour 000000, level 0x80
	0xe1514d69700ffabbull, // filter 3, rgb, colour 000000, level 0x80
	0xab148af6ee9c0560ull, // filter 4, rgb, colour 000000, level 0x80
	0xc77baa8f364acf6aull, // filter 0, argb, colour 000000, level 0x80
	0xf2a2317901eede23ull, // filter 1, argb, colour 000000, level 0x80
	0xab148af6ee9c0560ull, // filter 2, argb, colour 000000, level 0x80
	0xe1514d69700ffabbull, // filter 3, argb, colour 000000, level 0x80
	0xab148af6ee9c0560ull, // filter 4, argb, colour 000000, level 0x80
	0x6392b9b974fe41e4ull, // tint by gray, colour 000000, param 7, level 0x80
	0xf718f22467ca8833ull, // filter 0, rgb, colour 000000, level 0xff
	0xf718f22467ca8833ull, // filter 1, rgb, colour 000000, level 0xff
	0xa6497d82a9e48931ull, // filter 2, rgb, colour 000000, level 0xff
	0xc1fb617d2502f54eull, // filter 3, rgb, colour 000000, level 0xff
	0xa6497d82a9e48931ull, // filter 4, rgb, colour 000000, level 0xff
	0x6c37193ee91acbeaull, // filter 0, argb, colour 000000, level 0xff
	0xf718f22467ca8833ull, // filter 1, argb, colour 000000, level 0xff
	0xa6497d82a9e48931ull, // filter 2, argb, colour 000000, level 0xff
	0xc1fb617d2502f54eull, // filter 3, argb, colour 000000, level 0xff
	0xa6497d82a9e48931ull, // filter 4, argb, colour 000000, level 0xff
	0xf718f22467ca8833ull, // tint by gray, colour 000000, param 0, level 0xff
	0xf718f22467ca8833ull, // filter 0, rgb, colour 000000, level 0x100
	0xf718f22467ca8833ull, // filter 1, rgb, colour 000000, level 0x100
	0xb3ac2e6bd8c9c05cull, // filter 2, rgb, colour 000000, level 0x100
	0x9d4ff45a7647e76dull, // filter 3, rgb, colour 000000, level 0x100
	0xb3ac2e6bd8c9c05cull, // filter 4, rgb, colour 000000, level 0x100
	0x190dbdd7f6095b2dull, // filter 0, argb, colour 000000, level 0x100
	0xf718f22467ca8833ull, // filter 1, argb, colour 000000, level 0x100
	0xb3ac2e6bd8c9c05cull, // filter 2, argb, colour 000000, level 0x100
	0x9d4ff45a7647e76dull, // filter 3, argb, colour 000000, level 0x100
	0xb3ac2e6bd8c9c05cull, // filter 4, argb, colour 000000, level 0x100
	0xf718f22467ca8833ull, // tint by gray, colour 000000, param 1, level 0x100
	0x5aa8a55206aa7d32ull, // filter 0, rgb, colour 010080, level 0x0
	0x436b79314fd9e17cull, // filter 1, rgb, colour 010080, level 0x0
	0x5aa8a55206aa7d32ull, // filter 2, rgb, colour 010080, level 0x0
	0x5aa8a55206aa7d32ull, // filter 3, rgb, colour 010080, level 0x0
	0x5aa8a55206aa7d32ull, // filter 4, rgb, colour 010080, level 0x0
	0xed74a8f46721df55ull, // filter 0, argb, colour 010080, level 0x0
	0x436b79314fd9e17cull, // filter 1, argb, colour 010080, level 0x0
	0x5aa8a55206aa7d32ull, // filter 2, argb, colour 010080, level 0x0
	0x5aa8a55206aa7d32ull, // filter 3, argb, colour 010080, level 0x0
	0x5aa8a55206aa7d32ull, // filter 4, argb, colour 010080, level 0x0
	0x21ecbdc04b491cdbull, // tint by gray, colour 010080, param 6, level 0x0
	0x97c3f6848f7c6593ull, // filter 0, rgb, colour 010080, level 0x1
	0x5f8d9fd01677d4f0ull, // filter 1, rgb, colour 010080, level 0x1
	0x97c3f6848f7c6593ull, // filter 2, rgb, colour 010080, level 0x1
	0x0246b54fd68e443full, // filter 3, rgb, colour 010080, level 0x1
	0x97c3f6848f7c6593ull, // filter 4, rgb, colour 010080, level 0x1
	0x99f435efa297d67full, // filter 0, argb, colour 010080, level 0x1
	0x5f8d9fd01677d4f0ull, // filter 1, argb, colour 010080, level 0x1
	0x97c3f6848f7c6593ull, // filter 2, argb, colour 010080, level 0x1
	0x0246b54fd68e443full, // filter 3, argb, colour 010080, level 0x1
	0x97c3f6848f7c6593ull, // filter 4, argb, colour 010080, level 0x1
	0x488cc94153c19aaeull, // tint by gray, colour 010080, param 7, level 0x1
	0x94af0b83e705f389ull, // filter 0, rgb, colour 010080, level 0x7f
	0xb1ca0b6508d41704ull, // filter 1, rgb, colour 010080, level 0x7f
	0xc20365e2db0ee3f6ull, // filter 2, rgb, colour 010080, level 0x7f
	0xcba432b1d5383a3cull, // filter 3, rgb, colour 010080, level 0x7f
	0x94af0b83e705f389ull, // filter 4, rgb, colour 010080, level 0x7f
	0xe45e23fbce6cd87cull, // filter 0, argb, colour 010080, level 0x7f
	0xb1ca0b6508d41704ull, // filter 1, argb, colour 010080, level 0x7f
	0xc20365e2db0ee3f6ull, // filter 2, argb, colour 010080, level 0x7f
	0xcba432b1d5383a3cull, // filter 3, argb, colour 010080, level 0x7f
	0x94af0b83e705f389ull, // filter 4, argb, colour 010080, level 0x7f
	0x14735b692845d2fbull, // tint by gray, colour 010080, param 0, level 0x7f
	0x55230d376729a6d9ull, // filter 0, rgb, colour 010080, level 0x80
	0x1ceeb16bba9524b8ull, // filter 1, rgb, colour 010080, level 0x80
	0x96d3bf129f1b05fdull, // filter 2, rgb, colour 010080, level 0x80
	0x711cc491bd75e016ull, // filter 3, rgb, colour 010080, level 0x80
	0x55230d376729a6d9ull, // filter 4, rgb, colour 010080, level 0x80
	0xc77baa8f364acf6aull, // filter 0, argb, colour 010080, level 0x80
	0x1ceeb16bba9524b8ull, // filter 1, argb, colour 010080, level 0x80
	0x96d3bf129f1b05fdull, // filter 2, argb, colour 010080, level 0x80
	0x711cc491bd75e016ull, // filter 3, argb, colour 010080, level 0x80
	0x55230d376729a6d9ull, // filter 4, argb, colour 010080, level 0x80
	0xe2071a0b5986757cull, // tint by gray, colour 010080, param 1, level 0x80
	0x480d4b76edf9eec8ull, // filter 0, rgb, colour 010080, level 0xff
	0x2cc6d0aa1204de5bull, // filter 1, rgb, colour 010080, level 0xff
	0xe7f263956f3658b5ull, // filter 2, rgb, colour 010080, level 0xff
	0x4f1dfd476ed4044full, // filter 3, rgb, colour 010080, level 0xff
	0x480d4b76edf9eec8ull, // filter 4, rgb, colour 010080, level 0xff
	0x6c37193ee91acbeaull, // filter 0, argb, colour 010080, level 0xff
	0x2cc6d0aa1204de5bull, // filter 1, argb, colour 010080, level 0xff
	0xe7f263956f3658b5ull, // filter 2, argb, colour 010080, level 0xff
	0x4f1dfd476ed4044full, // filter 3, argb, colour 010080, level 0xff
	0x480d4b76edf9eec8ull, // filter 4, argb, colour 010080, level 0xff
	0x6a94fcd60b426f0aull, // tint by gray, colour 010080, param 2, level 0xff
	0x9e496a9b61ba2452ull, // filter 0, rgb, colour 010080, level 0x100
	0xb5f3bcacf669e479ull, // filter 1, rgb, colour 010080, level 0x100
	0x9f4fdb21fee37548ull, // filter 2, rgb, colour 010080, level 0x100
	0x9d591354a7e19e56ull, // filter 3, rgb, colour 010080, level 0x100
	0x9e496a9b61ba2452ull, // filter 4, rgb, colour 010080, level 0x100
	0x190dbdd7f6095b2dull, // filter 0, argb, colour 010080, level 0x100
	0xb5f3bcacf669e479ull, // filter 1, argb, colour 010080, level 0x100
	0x9f4fdb21fee37548ull, // filter 2, argb, colour 010080, level 0x100
	0x9d591354a7e19e56ull, // filter 3, argb, colour 010080, level 0x100
	0x9e496a9b61ba2452ull, // filter 4, argb, colour 010080, level 0x100
	0x6a94fcd60b426f0aull, // tint by gray, colour 010080, param 3, level 0x100
	0x0812819be16d7425ull, // displace, rgb, one map, nearest, level 0x0
	0x42a101446bef5574ull, // displace, rgb, one map, nearest, level 0x1
	0xbde75d835ce7a38full, // displace, rgb, one map, nearest, level 0x55
	0x1ce0993f5b676320ull, // displace, rgb, one map, nearest, level 0x80
	0x9ac1c6c8e9318727ull, // displace, rgb, one map, nearest, level 0xff
	0x3d4c70ae5868558eull, // displace, rgb, one map, nearest, level 0x100
	0x36371d54502e5bc0ull, // displace, rgb, one map, smooth, level 0x0
	0xa3e998c51bf7fc8aull, // displace, rgb, one map, smooth, level 0x1
	0x337e79d29f577d70ull, // displace, rgb, one map, smooth, level 0x55
	0x2262010fe6fae9a0ull, // displace, rgb, one map, smooth, level 0x80
	0x651ff79187959652ull, // displace, rgb, one map, smooth, level 0xff
	0x90d65870ed95fdc0ull, // displace, rgb, one map, smooth, level 0x100
	0x17256d1a3c1be0c9ull, // displace, rgb, two maps, nearest, level 0x0
	0x4ef40153535901d3ull, // displace, rgb, two maps, nearest, level 0x1
	0xd677cdc6bcd23b96ull, // displace, rgb, two maps, nearest, level 0x55
	0x48e438cbe447bd4full, // displace, rgb, two maps, nearest, level 0x80
	0xd5535dadfd6b75b2ull, // displace, rgb, two maps, nearest, level 0xff
	0xcd8cf7810e8a8076ull, // displace, rgb, two maps, nearest, level 0x100
	0x1bb773154202a40aull, // displace, rgb, two maps, smooth, level 0x0
	0x53d459f222ae0621ull, // displace, rgb, two maps, smooth, level 0x1
	0xf2a521b417a22580ull, // displace, rgb, two maps, smooth, level 0x55
	0xd42dcc16295dc860ull, // displace, rgb, two maps, smooth, level 0x80
	0xb7eac46d17880215ull, // displace, rgb, two maps, smooth, level 0xff
	0x3ba5c0739217f615ull, // displace, rgb, two maps, smooth, level 0x100
	0x5271cb48fbfd63e9ull, // blur, rgb, type 0, level 0
	0x699e1bb332d4c209ull, // blur, rgb, type 0, level 1
	0x3b9f22c0ce14818bull, // blur, rgb, type 0, level 2
	0x89999894ff591454ull, // blur, rgb, type 0, level 31
	0xcd828b8f0e628c81ull, // blur, rgb, type 0, level 32
	0xeb71fb9326565f73ull, // blur, rgb, type 0, level 63
	0x7822436eb7ab13fbull, // blur, rgb, type 0, level 64
	0xabe0ee0e7a25760full, // blur, rgb, type 0, level 100
	0xf1be1d35a2d5b457ull, // blur, rgb, type 0, level 255
	0x2214ea3c1f10de3full, // blur, rgb, type 0, level 256
	0xfec10d1bf6b56661ull, // blur, rgb, type 1, level 0
	0x3f98128221f8b025ull, // blur, rgb, type 1, level 1
	0x144faeb291a5fcffull, // blur, rgb, type 1, level 2
	0x5239e22d17bc54e6ull, // blur, rgb, type 1, level 31
	0x840e705ee8f01d5bull, // blur, rgb, type 1, level 32
	0x20b331895b7661f9ull, // blur, rgb, type 1, level 63
	0xe4888bc83489242bull, // blur, rgb, type 1, level 64
	0x51299ba22e176d43ull, // blur, rgb, type 1, level 100
	0x129aeb246ac04d5full, // blur, rgb, type 1, level 255
	0xb0f1d32dae89a4e7ull, // blur, rgb, type 1, level 256
	0x4015e4690ae73709ull, // mosaic, rgb, blocks of 2, level 0x0
	0x6321919a29033ea1ull, // mosaic, rgb, blocks of 2, level 0x1
	0x53470737bed2b719ull, // mosaic, rgb, blocks of 2, level 0x80
	0xafc7ba4ef333cdc9ull, // mosaic, rgb, blocks of 2, level 0xff
	0xc879f6b1a40147a9ull, // mosaic, rgb, blocks of 3, level 0x0
	0xf29f4b5891f58a1cull, // mosaic, rgb, blocks of 3, level 0x1
	0x12e962c190dd9a8aull, // mosaic, rgb, blocks of 3, level 0x80
	0x4d352a51f94039aaull, // mosaic, rgb, blocks of 3, level 0xff
	0xc9eb47933360359dull, // mosaic, rgb, blocks of 8, level 0x0
	0x5b670f7db63dfab4ull, // mosaic, rgb, blocks of 8, level 0x1
	0x36d7a768cec8bdd6ull, // mosaic, rgb, blocks of 8, level 0x80
	0xc70845fa4ea69d35ull, // mosaic, rgb, blocks of 8, level 0xff
	0xa357cbc2cc03ee02ull, // mosaic, rgb, blocks of 41, level 0x0
	0x7c2a4f61afa0e9bbull, // mosaic, rgb, blocks of 41, level 0x1
	0x3fa8d47fc1d5bc2full, // mosaic, rgb, blocks of 41, level 0x80
	0x4806c230c1e8f1edull, // mosaic, rgb, blocks of 41, level 0xff
	0x1b6d4fe7d9c0f480ull, // vertical scale, rgb, factor 0x10000, case 0
	0x0aa0317b27b22ae8ull, // vertical scale, rgb, factor 0x10000, case 1
	0xa0d44064f4604eb1ull, // vertical scale, rgb, factor 0x10000, case 2
	0xf06c9e1613a39d88ull, // vertical scale, rgb, factor 0x10000, case 3
	0xad355d082d48c3b9ull, // vertical scale, rgb, factor 0x18000, case 0
	0x39019b96f6df60a8ull, // vertical scale, rgb, factor 0x18000, case 1
	0xa68bcda4cfdebe5bull, // vertical scale, rgb, factor 0x18000, case 2
	0x65965965354108faull, // vertical scale, rgb, factor 0x18000, case 3
	0xeb6d57653d93dc73ull, // vertical scale, rgb, factor 0xc000, case 0
	0x02c6c4ae2f8c9c07ull, // vertical scale, rgb, factor 0xc000, case 1
	0x4f9a9d281b4386c1ull, // vertical scale, rgb, factor 0xc000, case 2
	0x0f2b18e2d690fe5bull, // vertical scale, rgb, factor 0xc000, case 3
	0x9d91a50c2a757ff4ull, // vertical scale, rgb, factor 0x12345, case 0
	0x3bc74dc606564623ull, // vertical scale, rgb, factor 0x12345, case 1
	0x30695dc7231decb8ull, // vertical scale, rgb, factor 0x12345, case 2
	0x071b58e2d42dac07ull, // vertical scale, rgb, factor 0x12345, case 3
	0x3f4ff193d6304903ull, // vertical scale, rgb, factor 0x40000, case 0
	0x2f10f322d8e4a5a9ull, // vertical scale, rgb, factor 0x40000, case 1
	0x2833ebcd92e3ac58ull, // vertical scale, rgb, factor 0x40000, case 2
	0x374af2afdcc9abc5ull, // vertical scale, rgb, factor 0x40000, case 3
	0xb36b249a60a46bf3ull, // skew, rgb, case 0
	0xa3324132170b8e90ull, // skew, rgb, case 1
	0x829c04b7544e69c8ull, // skew, rgb, case 2
	0x80ba8a44467f235aull, // skew, rgb, case 3
	0xd82e5136f1faf85full, // skew, rgb, case 4
	0xd9e89829505db4faull, // skew, rgb, case 5
	0x0812819be16d7425ull, // displace, argb, one map, nearest, level 0x0
	0x42a101446bef5574ull, // displace, argb, one map, nearest, level 0x1
	0xbde75d835ce7a38full, // displace, argb, one map, nearest, level 0x55
	0x1ce0993f5b676320ull, // displace, argb, one map, nearest, level 0x80
	0x9ac1c6c8e9318727ull, // displace, argb, one map, nearest, level 0xff
	0x3d4c70ae5868558eull, // displace, argb, one map, nearest, level 0x100
	0x36371d54502e5bc0ull, // displace, argb, one map, smooth, level 0x0
	0xa3e998c51bf7fc8aull, // displace, argb, one map, smooth, level 0x1
	0x337e79d29f577d70ull, // displace, argb, one map, smooth, level 0x55
	0x2262010fe6fae9a0ull, // displace, argb, one map, smooth, level 0x80
	0x651ff79187959652ull, // displace, argb, one map, smooth, level 0xff
	0x90d65870ed95fdc0ull, // displace, argb, one map, smooth, level 0x100
	0x17256d1a3c1be0c9ull, // displace, argb, two maps, nearest, level 0x0
	0x4ef40153535901d3ull, // displace, argb, two maps, nearest, level 0x1
	0xd677cdc6bcd23b96ull, // displace, argb, two maps, nearest, level 0x55
	0x48e438cbe447bd4full, // displace, argb, two maps, nearest, level 0x80
	0xd5535dadfd6b75b2ull, // displace, argb, two maps, nearest, level 0xff
	0xcd8cf7810e8a8076ull, // displace, argb, two maps, nearest, level 0x100
	0x1bb773154202a40aull, // displace, argb, two maps, smooth, level 0x0
	0x53d459f222ae0621ull, // displace, argb, two maps, smooth, level 0x1
	0xf2a521b417a22580ull, // displace, argb, two maps, smooth, level 0x55
	0xd42dcc16295dc860ull, // displace, argb, two maps, smooth, level 0x80
	0xb7eac46d17880215ull, // displace, argb, two maps, smooth, level 0xff
	0x3ba5c0739217f615ull, // displace, argb, two maps, smooth, level 0x100
	0x5271cb48fbfd63e9ull, // blur, argb, type 0, level 0
	0x699e1bb332d4c209ull, // blur, argb, type 0, level 1
	0x3b9f22c0ce14818bull, // blur, argb, type 0, level 2
	0x89999894ff591454ull, // blur, argb, type 0, level 31
	0xcd828b8f0e628c81ull, // blur, argb, type 0, level 32
	0xeb71fb9326565f73ull, // blur, argb, type 0, level 63
	0x7822436eb7ab13fbull, // blur, argb, type 0, level 64
	0xabe0ee0e7a25760full, // blur, argb, type 0, level 100
	0xf1be1d35a2d5b457ull, // blur, argb, type 0, level 255
	0x2214ea3c1f10de3full, // blur, argb, type 0, level 256
	0xfec10d1bf6b56661ull, // blur, argb, type 1, level 0
	0x3f98128221f8b025ull, // blur, argb, type 1, level 1
	0x144faeb291a5fcffull, // blur, argb, type 1, level 2
	0x5239e22d17bc54e6ull, // blur, argb, type 1, level 31
	0x840e705ee8f01d5bull, // blur, argb, type 1, level 32
	0x20b331895b7661f9ull, // blur, argb, type 1, level 63
	0xe4888bc83489242bull, // blur, argb, type 1, level 64
	0x51299ba22e176d43ull, // blur, argb, type 1, level 100
	0x129aeb246ac04d5full, // blur, argb, type 1, level 255
	0xb0f1d32dae89a4e7ull, // blur, argb, type 1, level 256
	0x4015e4690ae73709ull, // mosaic, argb, blocks of 2, level 0x0
	0x6321919a29033ea1ull, // mosaic, argb, blocks of 2, level 0x1
	0x53470737bed2b719ull, // mosaic, argb, blocks of 2, level 0x80
	0xafc7ba4ef333cdc9ull, // mosaic, argb, blocks of 2, level 0xff
	0xc879f6b1a40147a9ull, // mosaic, argb, blocks of 3, level 0x0
	0xf29f4b5891f58a1cull, // mosaic, argb, blocks of 3, level 0x1
	0x12e962c190dd9a8aull, // mosaic, argb, blocks of 3, level 0x80
	0x4d352a51f94039aaull, // mosaic, argb, blocks of 3, level 0xff
	0xc9eb47933360359dull, // mosaic, argb, blocks of 8, level 0x0
	0x5b670f7db63dfab4ull, // mosaic, argb, blocks of 8, level 0x1
	0x36d7a768cec8bdd6ull, // mosaic, argb, blocks of 8, level 0x80
	0xc70845fa4ea69d35ull, // mosaic, argb, blocks of 8, level 0xff
	0xa357cbc2cc03ee02ull, // mosaic, argb, blocks of 41, level 0x0
	0x7c2a4f61afa0e9bbull, // mosaic, argb, blocks of 41, level 0x1
	0x3fa8d47fc1d5bc2full, // mosaic, argb, blocks of 41, level 0x80
	0x4806c230c1e8f1edull, // mosaic, argb, blocks of 41, level 0xff
	0x1b6d4fe7d9c0f480ull, // vertical scale, argb, factor 0x10000, case 0
	0x0aa0317b27b22ae8ull, // vertical scale, argb, factor 0x10000, case 1
	0xa0d44064f4604eb1ull, // vertical scale, argb, factor 0x10000, case 2
	0xf06c9e1613a39d88ull, // vertical scale, argb, factor 0x10000, case 3
	0xad355d082d48c3b9ull, // vertical scale, argb, factor 0x18000, case 0
	0x39019b96f6df60a8ull, // vertical scale, argb, factor 0x18000, case 1
	0xa68bcda4cfdebe5bull, // vertical scale, argb, factor 0x18000, case 2
	0x65965965354108faull, // vertical scale, argb, factor 0x18000, case 3
	0xeb6d57653d93dc73ull, // vertical scale, argb, factor 0xc000, case 0
	0x02c6c4ae2f8c9c07ull, // vertical scale, argb, factor 0xc000, case 1
	0x4f9a9d281b4386c1ull, // vertical scale, argb, factor 0xc000, case 2
	0x0f2b18e2d690fe5bull, // vertical scale, argb, factor 0xc000, case 3
	0x9d91a50c2a757ff4ull, // vertical scale, argb, factor 0x12345, case 0
	0x3bc74dc606564623ull, // vertical scale, argb, factor 0x12345, case 1
	0x30695dc7231decb8ull, // vertical scale, argb, factor 0x12345, case 2
	0x071b58e2d42dac07ull, // vertical scale, argb, factor 0x12345, case 3
	0x3f4ff193d6304903ull, // vertical scale, argb, factor 0x40000, case 0
	0x2f10f322d8e4a5a9ull, // vertical scale, argb, factor 0x40000, case 1
	0x2833ebcd92e3ac58ull, // vertical scale, argb, factor 0x40000, case 2
	0x374af2afdcc9abc5ull, // vertical scale, argb, factor 0x40000, case 3
	0xb36b249a60a46bf3ull, // skew, argb, case 0
	0xa3324132170b8e90ull, // skew, argb, case 1
	0x829c04b7544e69c8ull, // skew, argb, case 2
	0x80ba8a44467f235aull, // skew, argb, case 3
	0xd82e5136f1faf85full, // skew, argb, case 4
	0xd9e89829505db4faull, // skew, argb, case 5
	0xf434e14d6b0a93c6ull, // skew, far, case 0
	0x3fbc0f942be616d6ull, // skew, far, case 1
	0x2516330b0542db3bull, // skew, far, case 2
	0x15821fa5b885c751ull, // skew, far, case 3
	0x7d7f71e22bbd1a67ull, // vertical scale, far, case 0
	0x0eb11fc8af0a4583ull, // vertical scale, far, case 1
	0x0eb11fc8af0a4583ull, // vertical scale, far, case 2
