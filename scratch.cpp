#include "shared-from-this/shared.h"
#include "shared-from-this/weak.h"

struct T : public EnableSharedFromThis<T> {};

struct Y : T {};

struct Z : Y {};


int main () {
    SharedPtr<T> t(new T);
}