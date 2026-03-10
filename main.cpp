#include <memory>
#include <vector>
#include <Eigen/Dense>
#include <set>
#include <cassert>
#include <iostream>

struct System {
  Eigen::MatrixXd A;
  Eigen::VectorXd b;
  double h{0};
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
  virtual void update(const Eigen::VectorXd& x, int n1, int n2) {}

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

  void stamp(System& sys, int n1, int n2, int) const override {
    if (sys.h == 0) return;

    double G = C_ / sys.h;

    if (n1 != -1)             sys.A(n1, n1) += G;
    if (n1 != -1 && n2 != -1) sys.A(n1, n2) -= G;
    if (n1 != -1 && n2 != -1) sys.A(n2, n1) -= G;
    if (n2 != -1)             sys.A(n2, n2) += G;

    double Ieq = G * v_prev_;
    if (n1 != -1) sys.b(n1) += Ieq;
    if (n2 != -1) sys.b(n2) -= Ieq;
  }

  void update(const Eigen::VectorXd& x, int n1, int n2) override {
    v_prev_ = (n1 != -1 ? x(n1) : 0.0) - (n2 != -1 ? x(n2) : 0.0);
  }

  double C_;
  double v_prev_{0};
};

class ComponentGraph {
public:
  template <typename U>
  void add_edge(int n1, int n2, U&& component) {
    edges_.push_back({n1, n2, std::forward<U>(component)});
  }

  System solve(double h = 0) const {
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
    System sys{Eigen::MatrixXd::Zero(size, size), Eigen::VectorXd::Zero(size), h};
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

  std::vector<Eigen::VectorXd> solve_transient(double t_end, double h) {
    std::vector<Eigen::VectorXd> results;
    for (double t = 0; t < t_end; t += h) {
      System sys = solve(h);
      Eigen::VectorXd x = sys.A.colPivHouseholderQr().solve(sys.b);
      for (auto& edge : edges_) {
        edge.component->update(x, edge.n1, edge.n2);
      }
      results.push_back(x);
    }
    return results;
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
  g.add_edge(0, -1, std::make_unique<Component::Source>(10));      // 10V source
  g.add_edge(0,  1, std::make_unique<Component::Resistor>(1e3));   // 1kΩ
  g.add_edge(1, -1, std::make_unique<Component::Capacitor>(1e-6)); // 1μF
  auto results = g.solve_transient(5e-3, 1e-4);
  for (auto& x : results) {
    std::cout << x.transpose() << std::endl;
  }
  return 0;
};
