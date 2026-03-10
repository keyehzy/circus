struct Node {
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
  explicit Node(Type type) : type(type) {}
};

struct Node::Resistor : public Node {
  Resistor() : Node(Type::Resistor) {}
};

struct Node::Source : public Node {
  Source() : Node(Type::Source) {}
};

struct Node::Capacitor : public Node {
  Capacitor() : Node(Type::Capacitor) {}
};

int main() {
  return 0;
};
