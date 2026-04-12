int XORshift32(int* seed)
{
    int x = *seed;
    x ^= x<<13;
    x ^= x>>17;
    x ^= x<<5;
    *seed = x;
    return x;
}
int energy_change(int* neighbors, int spin)
{
    int spin_sum = 0;
    for (int i = 0; i<4; i++)
    {
        spin_sum += neighbors[i];
    }
    int energ_ch = 2*spin*spin_sum;
    return energ_ch;
}
__kernel void ChangingState(__read_only image2d_t SysSpins, __write_only image2d_t intermid, float temprature)
{
    int2 id = (int2)(get_global_id(0), get_global_id(1));
    sampler_t smp = CLK_ADDRESS_CLAMP_TO_EDGE|CLK_FILTER_NEAREST|CLK_NORMALIZED_COORDS_FALSE;
    int4 spinState = read_imagei(SysSpins, smp, id);
    if (spinState.z == 1)
    {
        spinState.z = 0;
        int s = spinState.x;
        XORshift32(&s);
        spinState.x = s;
        int neigbors[4];
        neigbors[0] = read_imagei(SysSpins, smp, (int2)((id.x+511)%512, id.y)).y;
        neigbors[1] = read_imagei(SysSpins, smp, (int2)(id.x, (id.y+511)%512)).y;
        neigbors[2] = read_imagei(SysSpins, smp, (int2)((id.x+513)%512, id.y)).y;
        neigbors[3] = read_imagei(SysSpins, smp, (int2)(id.x, (id.y+513)%512)).y;
        float energ_ch = (float)energy_change(neigbors, spinState.y);
        
        float prob =(float)abs(s)/2147483647.0f;
        float coef = exp(-energ_ch/(temprature));
        if ((prob<=coef && coef<1.0f) || coef>=1.0f)
        {
            spinState.y = -spinState.y;
            spinState.w = (int)(energ_ch/2);
        }
        else
        {
             spinState.w = -(int)(energ_ch/2);
        }
        
    }
    else if(spinState.z == 0)
    {
        spinState.z = 1;
        spinState.w = 0;
    }
    write_imagei(intermid, id, spinState);
}

__kernel void WritingBuffer(__write_only image2d_t SysSpins, __read_only image2d_t intermid)
{
    int2 id = (int2)(get_global_id(0), get_global_id(1));
    sampler_t smp = CLK_ADDRESS_CLAMP_TO_EDGE|CLK_FILTER_NEAREST|CLK_NORMALIZED_COORDS_FALSE;
    int4 spinState = read_imagei(intermid, smp, id);
    write_imagei(SysSpins, id, spinState);
}