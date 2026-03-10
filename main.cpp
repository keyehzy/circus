#include <memory>
#include <vector>
#include <Eigen/Dense>
#include <set>
#include <cassert>
#include <iostream>

struct System {
  Eigen::MatrixXd A;
  Eigen::VectorXd b;
};

struct Component {
  enum class Type {
    Resistor,
    Source,
    Capacitor,
  };

  Type type;

  Component() = default;
  virtual ~Component() = default;

  struct Resistor;
  struct Source;
  struct Capacitor;

  virtual void stamp(System& sys, int n1, int n2, int k) const = 0;

protected:
  explicit Component(Type type) : type(type) {}
};

struct Component::Resistor : public Component {
  Resistor(double R) : Component(Type::Resistor), R_(R) {}

  void stamp(System& sys, int n1, int n2, int) const override {
    if (n1 != -1)             sys.A(n1, n1) += 1 / R_;
    if (n1 != -1 && n2 != -1) sys.A(n1, n2) -= 1 / R_;
    if (n1 != -1 && n2 != -1) sys.A(n2, n1) -= 1 / R_;
    if (n2 != -1)             sys.A(n2, n2) += 1 / R_;
  }

  double R_;
};

struct Component::Source : public Component {
  Source(double V) : Component(Type::Source), V_(V) {}

  void stamp(System& sys, int n1, int n2, int k) const override {
    assert(k != -1);
    if (n1 != -1) sys.A(k, n1) += 1;
    if (n2 != -1) sys.A(k, n2) -= 1;
    if (n1 != -1) sys.A(n1, k) += 1;
    if (n2 != -1) sys.A(n2, k) -= 1;
    sys.b(k)      = V_;
  }

  double V_;
};

struct Component::Capacitor : public Component {
  Capacitor(double C) : Component(Type::Capacitor), C_(C) {}

  void stamp(System& sys, int n1, int n2, int k) const override {}

  double C_;
};

class ComponentGraph {
public:
  template <typename U>
  void add_edge(int n1, int n2, U&& component) {
    edges_.push_back({n1, n2, std::forward<U>(component)});
  }

  System solve() const {
    std::set<int> node_set;
    int num_vsources = 0;
    for (auto& edge : edges_) {
      if (edge.n1 != -1) node_set.insert(edge.n1);
      if (edge.n2 != -1) node_set.insert(edge.n2);
      if (edge.component->type == Component::Type::Source) num_vsources += 1;
    }
    int num_nodes = node_set.size();
    int size = num_nodes + num_vsources;
    int vsource_counter = 0;
    Eigen::MatrixXd A = Eigen::MatrixXd::Zero(size, size);
    Eigen::VectorXd b = Eigen::VectorXd::Zero(size);
    System sys{Eigen::MatrixXd::Zero(size, size), Eigen::VectorXd::Zero(size)};
    for (auto& edge : edges_) {
      int k = -1;
      if (edge.component->type == Component::Type::Source) {
        k = num_nodes + vsource_counter;
        vsource_counter++;
      }
      edge.component->stamp(sys, edge.n1, edge.n2, k);
    }
    return sys;
  }

private:
  struct Edge {
    int n1, n2;
    std::unique_ptr<Component> component;
  };

  std::vector<Edge> edges_;
};

int main() {
  ComponentGraph g;
  g.add_edge(0, 1, std::make_unique<Component::Resistor>(10));
  g.add_edge(0, -1, std::make_unique<Component::Source>(20));
  //  g.add_edge(1, -1, std::make_unique<Component::Capacitor>(30));
  g.add_edge(1, -1, std::make_unique<Component::Resistor>(20));
  auto sys = g.solve();
  std::cout << sys.A << std::endl;
  std::cout << sys.b << std::endl;
  Eigen::VectorXd x = sys.A.colPivHouseholderQr().solve(sys.b);
  std::cout << x << std::endl;
  return 0;
};
