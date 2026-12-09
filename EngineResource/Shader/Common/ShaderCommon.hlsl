#define BEGIN_PUSH_CONSTANT()  \
cbuffer pushConstant {

#define DEFINE_PUSH_CONSTANT_PARAMETER(Type, Variable)  \
Type Variable;

#define END_PUSH_CONSTANT() \
 };

#define GET_MATERIAL_CONSTANT(structType, variableName, cbvIndex) ConstantBuffer<structType> variableName = ResourceDescriptorHeap[cbvIndex]

#define BEGIN_DEFINE_MATERIAL_CONSTANT_BUFFER(A)  \
struct A {

#define DEFINE_MATERIAL_CONSTANT_PARAMETER(Type, Variable)  \
Type Variable;

#define END_DEFINE_MATERIAL_CONSTANT_BUFFER() };

#define DEFINE_MATERIAL_BIT_FLAG_PARAMETER(materialType, bitFlagGroupName, bitFlagName, bitIndex) \
bool get##bitFlagName(materialType material) { return (material.bitFlagGroupName & (1u << (bitIndex))) != 0u; }

static const uint kInvalidUint16 = 0xFFFFu;
static const uint kInvalidUint32 = 0xFFFFFFFFu;