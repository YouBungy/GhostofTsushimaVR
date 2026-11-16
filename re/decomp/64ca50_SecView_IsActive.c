// SecView_IsActive @ 14064ca50

ulonglong SecView_IsActive(longlong param_1)

{
  ulonglong in_RAX;
  
  if (*(longlong *)(param_1 + 0xe8) == 0) {
    return in_RAX & 0xffffffffffffff00;
  }
  return (ulonglong)*(byte *)(*(longlong *)(param_1 + 0xe0) + 0x19b4);
}

