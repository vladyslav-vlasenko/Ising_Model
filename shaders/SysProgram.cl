int XORshift32(int* state)
{
    int x = *state;
    x ^= x<<13;
    x ^= x>>17;
    x ^= x<<5;
    *state = x;
    return x;
}

__kernel void Kernel(read_write image2d_t SysSpins)
{
    int2 id = (int2)(get_global_id(0), get_global_id(1));
    //sampler_t smp = CLK_ADDRESS_CLAMP|CLK_FILTER_NEAREST|CLK_NORMALIZED_COORDS_FALSE;
    int4 spinState = read_imagei(SysSpins, id);
    int s = spinState.x;
    XORshift32(&s);
    spinState.x = s;
    float prob = s * 1.0f/2147483647.0f;
    if (prob<0.5f)
    {
        spinState.y = -1;
    }
    if (prob>=0.5f)
    {
        spinState.y = 1;
    }
    write_imagei(SysSpins, id, spinState);
}