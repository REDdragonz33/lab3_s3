#ifndef LR3_BINARY_SERIALIZATION_H
#define LR3_BINARY_SERIALIZATION_H

#include <iosfwd>

class IStructure;
class PersistentHashTable;

void saveBinary(const IStructure& value, std::ostream& out);
void loadBinary(IStructure& value, std::istream& in);
void saveBinary(const PersistentHashTable& value, std::ostream& out);
void loadBinary(PersistentHashTable& value, std::istream& in);

#endif
