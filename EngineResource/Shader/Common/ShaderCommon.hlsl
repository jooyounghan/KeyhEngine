#define BEGIN_PUSH_CONSTANT()  \
cbuffer pushConstant {

#define DEFINE_PUSH_CONSTANT_PARAMETER(Type, Variable)  \
Type Variable;

#define END_PUSH_CONSTANT() \
 };

static const uint kInvalidUint16 = 0xFFFFu;
static const uint kInvalidUint32 = 0xFFFFFFFFu;

#define IsFlagSet(flags, flag) (((flags) & (flag)) != 0)

uint divideRoundUp(uint value, uint divisor)
{
    return (value + divisor - 1) / divisor;
}

uint alignUp(uint value, uint alignment)
{
    return divideRoundUp(value, alignment) * alignment;
}
