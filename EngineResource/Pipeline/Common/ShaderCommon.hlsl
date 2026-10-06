#define BEGIN_PUSH_CONSTANT()  \
cbuffer pushConstant {

#define DEFINE_PUSH_CONSTANT_PARAMETER(Type, Variable)  \
Type Variable;

#define END_PUSH_CONSTANT() \
 };

#define BEGIN_DEFINE_MATERIAL_CONSTANT_BUFFER(A)  \
struct A {

#define DEFINE_MATERIAL_CONSTANT_PARAMETER(Type, Variable)  \
Type Variable;

#define END_DEFINE_MATERIAL_CONSTANT_BUFFER() };

#define GET_MATERIAL_CONSTANT(structType, variableName, cbvIndex) ConstantBuffer<structType> variableName = ResourceDescriptorHeap[cbvIndex]
