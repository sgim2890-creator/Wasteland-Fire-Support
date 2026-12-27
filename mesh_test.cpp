#include "mesh_builder.h"
int main(){
 auto data=wfsmesh::source(L"Data/Fallout4 - Meshes.ba2");
 auto out=wfsmesh::build(data);
 std::ofstream f("../build/Flight.nif",std::ios::binary);
 f.write(reinterpret_cast<char*>(out.data()),out.size());
 printf("mesh %zu crc %08X\n",out.size(),wfsmesh::crc(out));
 return f?0:1;
}
