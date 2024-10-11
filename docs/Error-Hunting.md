**0x800529d_0x80050da_read_error_null - FALSE POSITIVE**

<img width="1094" alt="Screenshot 2024-09-11 at 11 03 26 AM" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/5300261c-ae94-4a19-b30a-061ceb34ff54">

<img width="529" alt="Screenshot 2024-09-11 at 11 04 34 AM" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/e853297d-df45-4770-9438-b04d66053e91">

<img width="571" alt="MAL_I2C_StateTypeDef conflict HVar1;" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/4404813a-7e5f-4c94-bf39-6f89f93f55c2">

<img width="303" alt="(gdb) print 0x40005400" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/bbc098b1-776d-4873-9bf5-a8d6eadd2b0a">

<img width="1131" alt="Screenshot 2024-09-11 at 12 03 34 PM" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/54e3f17e-9899-4f58-8439-62732cb1b8d2">

**14th bit of the actual Instance in binary (above) is set to 1 which means DMA has been activated (i.e. Multifuzz has injected a value with the DMA turned on)  But if we look below we see that during the Instance initialization the value of “hdmatx” is set as 0x0 (or zero) so when the fuzzer injects a value with DMA on the program crashes This is an example of a false positive**

**0x80031a1_0x80030b4_read_error_null**
<img width="771" alt="Screenshot 2024-10-04 at 12 18 32 PM" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/93b304e0-4a1a-41a9-bbb9-5d1525a884a8">

segmentation fault at 0x08003188 :
this->FirmataStream might be non-null
this->FirmataStream->super_Print or its _vptr (vtable) could be null or incorrectly initialized.

<img width="835" alt="Screenshot 2024-10-04 at 12 43 13 PM" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/af384c1c-8024-494e-9f55-b1b6d67de793">

Vtable (vptr) value is null:
<img width="435" alt="0x20000600 RtcHandle+12" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/eacc782f-e74d-4992-8a4c-c471596d69a7">


<img width="683" alt="Screenshot 2024-10-04 at 12 34 03 PM" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/cec907fa-4dad-487b-9a6c-53937241b7ee">

**Still Investigating where null setting happened**

**0x800298f_0x8009214_write_error**

<img width="442" alt="(qdb) c" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/b1267045-1549-4c9f-9286-8a7e48d5d6aa">

<img width="410" alt="(gdb) disassem" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/3d7364ca-4b2d-4db9-9f50-775529eaea23">

<img width="732" alt="Screenshot 2024-10-04 at 12 52 43 PM" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/c8b8c20e-ad11-4c73-a65e-2fdd930973d8">

possible that r3 is pointing to an invalid or protected memory area?
puVar1 (which is derived from __s in the memset call) is not correctly initialized or points to invalid memory 

r0 -> destination (__s )
r1 -> value to set (__c )
r2 ->  number of bytes to set (__n )

<img width="147" alt="$1 = 672168205" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/9bd8d9f9-d970-48bf-8d2e-8c4018559d2e">

672168205 = 0x2810790D in hex
r2 value also seems so large

<img width="432" alt="0x2810790d" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/b5ac3e9d-2b12-4ec5-a0de-f69f3cf351b4">

**it’s accessing inaccessible region ??**
**Still investigating**
