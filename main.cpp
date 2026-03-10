#include <memory>
#include <vector>
#include <Eigen/Dense>

struct Component {
  enum class Type {
    Resistor,
    Source,
    Capacitor,
  };

  Type type;

  struct Resistor;
  struct Source;
  struct Capacitor;

protected:
  explicit Component(Type type) : type(type) {}
};

struct Component::Resistor : public Component {
  Resistor(double R) : Component(Type::Resistor), R_(R) {}

  double R_;
};

struct Component::Source : public Component {
  Source(double V) : Component(Type::Source), V_(V) {}

  double V_;
};

struct Component::Capacitor : public Component {
  Capacitor(double C) : Component(Type::Capacitor), C_(C) {}

  double C_;
};

class ComponentGraph {
public:
  template <typename U>
  void add_edge(int t1, int t2, U&& component) {
    edges_.push_back({t1, t2, std::forward<U>(component)});
  }

private:
  struct Edge {
    int t1, t2;
    std::unique_ptr<Component> component;
  };

  std::vector<Edge> edges_;
};

int main() {
  ComponentGraph g;
  g.add_edge(1, 2, std::make_unique<Component::Resistor>(10));
  g.add_edge(1, 0, std::make_unique<Component::Source>(20));
  g.add_edge(2, 0, std::make_unique<Component::Capacitor>(30));
  return 0;
};
