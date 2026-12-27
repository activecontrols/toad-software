// this silliness is b/c Arduino.h defines main as weak which creates linker problems

int sitl_entry();
int main() {
  sitl_entry();
}
