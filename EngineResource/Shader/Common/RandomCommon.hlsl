uint generateRandomUint(uint randomSeed)
{
    uint value = randomSeed + 0x9E3779B9u;
    value ^= value << 13;
    value ^= value >> 17;
    value ^= value << 5;
    return value;
}

uint generateRandomUint(uint min, uint max, uint randomSeed)
{
    return min + (generateRandomUint(randomSeed) % (max - min));
}

uint generateRandomUint(uint min, uint max, uint randomSeed1, uint randomSeed2)
{
    return generateRandomUint(min, max, randomSeed1 ^ (randomSeed2 + 0x9E3779B9u));
}

float generateRandomFloat(uint randomSeed)
{
    return (float)(generateRandomUint(randomSeed) >> 8) * (1.0f / 16777216.0f);
}

float generateRandomFloat(float min, float max, uint randomSeed)
{
    return min + (max - min) * generateRandomFloat(randomSeed);
}

float generateRandomFloat(uint randomSeed1, uint randomSeed2)
{
    return generateRandomFloat(randomSeed1 ^ (randomSeed2 + 0x9E3779B9u));
}

float generateRandomFloat(float min, float max, uint randomSeed1, uint randomSeed2)
{
    return min + (max - min) * generateRandomFloat(randomSeed1, randomSeed2);
}