0x800529d_0x80050da_read_error_null - FALSE POSITIVE
<img width="1094" alt="Screenshot 2024-09-11 at 11 03 26 AM" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/5300261c-ae94-4a19-b30a-061ceb34ff54">
<img width="529" alt="Screenshot 2024-09-11 at 11 04 34 AM" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/e853297d-df45-4770-9438-b04d66053e91">
<img width="571" alt="MAL_I2C_StateTypeDef conflict HVar1;" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/4404813a-7e5f-4c94-bf39-6f89f93f55c2">
<img width="303" alt="(gdb) print 0x40005400" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/bbc098b1-776d-4873-9bf5-a8d6eadd2b0a">
<img width="1131" alt="Screenshot 2024-09-11 at 12 03 34 PM" src="https://github.cs.adelaide.edu.au/Mobile-And-Wireless-Systems-2024/FuzzTrapGamma/assets/4048/54e3f17e-9899-4f58-8439-62732cb1b8d2">
14th bit of the actual Instance in binary (above) is set to 1 which means DMA has been activated (i.e. Multifuzz has injected a value with the DMA turned on)  But if we look below we see that during the Instance initialization the value of “hdmatx” is set as 0x0 (or zero) so when the fuzzer injects a value with DMA on the program crashes This is an example of a false positive


