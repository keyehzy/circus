#include <vector>
#include <unordered_set>

struct Component {
  enum class Type {
    Resistor,
    Source,
    Capacitor,
  };

  Type type;
  int t1_, t2_; // terminals, GND=0

  struct Resistor;
  struct Source;
  struct Capacitor;

protected:
  explicit Component(Type type, int t1, int t2) : type(type), t1_(t1), t2_(t2) {}
};

struct Component::Resistor : public Component {
  Resistor(double R, int t1, int t2) : R_(R), Component(Type::Resistor, t1, t2) {}

  double R_;
};

struct Component::Source : public Component {
  Source(double V, int t1, int t2) : V_(V), Component(Type::Source, t1, t2) {}

  double V_;
};

struct Component::Capacitor : public Component {
  Capacitor(double C, int t1, int t2) : C_(C), Component(Type::Capacitor, t1, t2) {}

  double C_;
};

class ComponentGraph {
};


int main() {
  std::unordered_set<std::unique_ptr<Component>> g;
  g.insert(std::make_unique<Component::Resistor>(1, 2, 10));
  g.insert(std::make_unique<Component::Source>(1, 0, 20));
  g.insert(std::make_unique<Component::Capacitor>(2, 0, 30));
  return 0;
};
