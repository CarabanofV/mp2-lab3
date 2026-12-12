#ifndef ALGEBRAIC_EXPRESSION_TRANSLATOR_H
#define ALGEBRAIC_EXPRESSION_TRANSLATOR_H

#include <iostream>
#include <cmath>

using namespace std;

constexpr size_t MAX_VECTOR_SIZE = 100000000;
constexpr size_t COEFF = 2;


constexpr double COMPARE_NUM = 0.0000001;

template<typename T>
class Vector
{
protected:
  size_t elem_count;
  size_t storage_capacity;
  T* storage;
  static size_t checked_size(size_t requested_size) {
    if (requested_size == 0)
      throw out_of_range("Vector size should be greater than zero");
    if (requested_size > MAX_VECTOR_SIZE)
      throw out_of_range("Too much vector size");
    return requested_size;
  }
  static size_t expanded_capacity(size_t current_size) {
    if (current_size > (MAX_VECTOR_SIZE - 1) / COEFF)
      return MAX_VECTOR_SIZE;

    return current_size * COEFF + 1;
  }
  void reallocate(size_t target_capacity) {
    T* new_storage = new T[target_capacity]();

    try {
      for (size_t idx = 0; idx < elem_count; ++idx)
        new_storage[idx] = storage[idx];
    }
    catch (...) {
      delete[] new_storage;
      throw;
    }
    delete[] storage;
    storage = new_storage;
    storage_capacity = target_capacity;
  }
public:
  explicit Vector(size_t initial_size = 0) {
    if (initial_size == 0) {
      storage = nullptr;
      elem_count = 0;
      storage_capacity = 0;
    } else {
      elem_count = checked_size(initial_size);
      storage_capacity = expanded_capacity(elem_count);
      storage = new T[storage_capacity]();
    }
  }
  Vector(const Vector& other): elem_count(other.elem_count), storage_capacity(other.storage_capacity), storage(storage_capacity == 0 ? nullptr : new T[storage_capacity]()) {
    try {
      for (size_t idx = 0; idx < elem_count; ++idx)
        storage[idx] = other.storage[idx];
    }
    catch (...) {
      delete[] storage;
      throw;
    }
  }
  Vector& operator=(const Vector& other) {
    if (this != &other) {
      Vector temp(other);
      swap(elem_count, temp.elem_count);
      swap(storage_capacity, temp.storage_capacity);
      swap(storage, temp.storage);
    }
    return *this;
  }
  ~Vector() {
    delete[] storage;
    storage = nullptr;
    elem_count = 0;
    storage_capacity = 0;
  }
  void push_back(T value) {
    if (elem_count == MAX_VECTOR_SIZE)
      throw out_of_range("Vector reached maximum size");

    if (elem_count == storage_capacity)
      reallocate(expanded_capacity(elem_count));

    storage[elem_count] = value;
    ++elem_count;
  }
  void pop_back() {
    if (elem_count == 0)
      throw std::out_of_range("Vector is empty");
    storage[elem_count - 1] = T{};
    --elem_count;
  }
  T& operator[](size_t position) {
    if (position >= elem_count)
      throw out_of_range("Vector index out of range");
    return storage[position];
  }
  const T& operator[](size_t position) const {
    if (position >= elem_count)
      throw out_of_range("Vector index out of range");
    return storage[position];
  }

  const T& top() const {
    if (is_empty())
      throw std::out_of_range("Vector is empty");
    return storage[elem_count - 1];
  }

  size_t size() const noexcept { return elem_count; }
  size_t get_capacity() const noexcept { return storage_capacity; }
  bool is_empty() const noexcept { return elem_count == 0; }
};

template<class M>
class Stack: public Vector<M> {
public:
  const M& top() const {
    if (is_empty())
      throw std::out_of_range("Stack is empty");
    return this->storage[this->elem_count - 1];
  }
  void push(const M& value) {
    this->push_back(value);
  }
  void pop() {
    if (is_empty())
      throw std::out_of_range("Stack is empty");
    this->pop_back();
  }
  bool is_empty() const noexcept { return this->elem_count == 0; }
  bool is_full() const noexcept { return this->elem_count == this->storage_capacity; }
};

template<typename T>
class Queue {
protected:
  Stack<T> input;
  Stack<T> output;
  size_t capacity_limit;

  void transfer() {
    if (!output.is_empty())
      return;

    while (!input.is_empty()) {
      output.push(input.top());
      input.pop();
    }
  }
public:
  explicit Queue(size_t requested_limit = 100): capacity_limit(requested_limit) {
    if (capacity_limit == 0 || capacity_limit > MAX_VECTOR_SIZE)
      throw invalid_argument("Invalid queue capacity");
  }

  void push(const T& value) {
    if (is_full())
      throw overflow_error("Queue is full");
    input.push(value);
  }
  const T& front() {
    if (is_empty())
      throw out_of_range("Queue is empty");
    if (output.is_empty())
      transfer();
    return output.top();
  }
  void pop() {
    if (is_empty())
      throw out_of_range("Queue is empty");
    if (output.is_empty())
      transfer();
    output.pop();
  }

  size_t size() const noexcept {
    return input.size() + output.size();
  }
  size_t get_capacity() const noexcept {
    return capacity_limit;
  }

  bool is_empty() const noexcept {
    return input.is_empty() && output.is_empty();
  }
  bool is_full() const noexcept {
    return size() == capacity_limit;
  }
  void clear() {
    while (!input.is_empty())
      input.pop();
    while (!output.is_empty())
      output.pop();
  }
};












enum class  types {number, operation, open_bracket, close_bracket};

class Term{
protected:
  types kind;
public:
  virtual ~Term() = default;
  types get_type() const noexcept { return kind; }
};

class Number : public Term{
  double numeric_value;
public:
  explicit Number(double value){
  numeric_value = value;
  kind = types::number;
  }
  double get_value() const noexcept { return numeric_value; }
};

class Operation: public Term{
  char operation_symbol;
  size_t priority;
public:
  explicit Operation(char symbol){
    operation_symbol = symbol;
    if (operation_symbol == '+' || operation_symbol == '-'){
      priority = 1;
    }
    else if (operation_symbol == '*' || operation_symbol == '/'){
      priority = 2;
    }
    else {
      throw invalid_argument("Unknown operation");
    }
    kind = types::operation;
  }

  double apply(double left_operand, double right_operand) const {
    if (operation_symbol == '/' && abs(right_operand) < COMPARE_NUM)
      throw domain_error("Division by zero");

    double outcome = 0.0;

    switch (operation_symbol) {
      case '+':
        outcome = left_operand + right_operand;
        break;

      case '-':
        outcome = left_operand - right_operand;
        break;

      case '*':
        outcome = left_operand * right_operand;
        break;

      case '/':
        outcome = left_operand / right_operand;
        break;

      default:
        throw invalid_argument("Unknown operation");
    }

    if (!std::isfinite(outcome))
      throw overflow_error("Non-finite result");

    return outcome;
  }

  char get_operation() const noexcept {
    return operation_symbol;
  }

  size_t get_priority() const noexcept {
    return priority;
  }
};

class OpenBracket : public Term{
  char bracket_symbol;
public:
  OpenBracket(){
    bracket_symbol = '(';
    kind = types::open_bracket;
  }
};

class CloseBracket : public Term{
  char bracket_symbol;
public:
    CloseBracket(){
      bracket_symbol = ')';
      kind = types::close_bracket;
    }
};

class Translator{
protected:
  string expression;
  Vector<Term *> terms;
  Vector<Term *> polish_notation;

  static void clear_pointers(Vector<Term*>& pointer_vector) {
    while (pointer_vector.size() != 0)
      pointer_vector.pop_back();
  }
  void clear_terms() {
    clear_pointers(polish_notation);
    for (size_t idx = 0; idx < terms.size(); ++idx)
      delete terms[idx];
    clear_pointers(terms);
  }
  static bool is_digit(char symbol) noexcept {
    return symbol >= '0' && symbol <= '9';
  }
  void add_term(Term* new_term) {
    try {
      terms.push_back(new_term);
    }
    catch (...) {
      delete new_term;
      throw;
    }
  }
public:
  Translator(string expression_text): expression(expression_text) {}
  Translator(const Translator&) = delete;
  Translator& operator=(const Translator&) = delete;
  ~Translator() {
    for (size_t idx = 0; idx < terms.size(); ++idx) delete terms[idx];
  }
  void expression_to_terms() {
    clear_terms();
    try {
      bool reading_number = false;
      string number_text;
      bool separator_present = false;

      for (size_t idx = 0; idx < expression.size(); ++idx) {
        char symbol = expression[idx];
        if (isspace(static_cast<unsigned char>(symbol))) {
          if (reading_number) {
            if (number_text.back() == '.') { throw std::invalid_argument("Number finishes with separator"); }
            double parsed_value = stod(number_text);
            add_term(new Number(parsed_value));
            number_text.clear();
            reading_number = false;
            separator_present = false;
          }
          continue;
        }
        if (!reading_number) {
          if (is_digit(symbol) || symbol == '.' || symbol == ',') {
            reading_number = true;
            number_text = symbol;
            if (symbol == '.' || symbol == ',') {
              throw std::invalid_argument("Number started with separator");
            }
          } else {
            switch (symbol) {
              case '+':
              case '-':
              case '*':
              case '/':
                add_term(new Operation(symbol));
                break;
              case '(':
              case '[':
              case '{':
                add_term(new OpenBracket());
                break;
              case ')':
              case ']':
              case '}':
                add_term(new CloseBracket());
                break;
              default:
                throw invalid_argument("Unknown character at position " + to_string(idx + 1));
            }

          }
          continue;
        }
        if (reading_number) {
          if (is_digit(symbol) || symbol == '.' || symbol == ',') {
            if (symbol == '.' || symbol == ',') {
              if (separator_present) {throw std::invalid_argument("Repeated separator");}
              separator_present = true;
              number_text += '.';
            } else {
              number_text += symbol;
            }
          } else {
            if (number_text.back() == '.') { throw std::invalid_argument("Number finishes with separator"); }
            double parsed_value = stod(number_text);
            add_term(new Number(parsed_value));
            number_text.clear();
            reading_number = false;
            separator_present = false;
            switch (symbol) {
              case '+':
              case '-':
              case '*':
              case '/':
                add_term(new Operation(symbol));
                break;
              case '(':
              case '[':
              case '{':
                add_term(new OpenBracket());
                break;
              case ')':
              case ']':
              case '}':
                add_term(new CloseBracket());
                break;
              default:
                throw invalid_argument("Unknown character at position " + to_string(idx + 1));
            }
          }
          continue;
        }
      }
      if (reading_number) {
        if (number_text.back() == '.') { throw std::invalid_argument("Number finishes with separator"); }
        double parsed_value = stod(number_text);
        add_term(new Number(parsed_value));
      }
    }
    catch (...) {
      clear_terms();
      throw;
    }
  }

  int is_bracket_correct() {
    Stack<char> brackets;
    for (size_t idx = 0; idx < expression.size(); ++idx) {
      char symbol = expression[idx];
      switch (symbol) {
        case '(':
        case '[':
        case '{':
          brackets.push(symbol);
          break;
        case ')':
          if (brackets.is_empty() || brackets.top() != '(') { return 1; }
          brackets.pop();
          break;
        case ']':
          if (brackets.is_empty() || brackets.top() != '[') { return 1; }
          brackets.pop();
          break;
        case '}':
          if (brackets.is_empty() || brackets.top() != '{') { return 1; }
          brackets.pop();
          break;
      }
    }
    return !brackets.is_empty();
  }

  void syntax_check() {
    if (terms.size() == 0) throw invalid_argument("Empty expression");
    if (is_bracket_correct() == 1) throw invalid_argument("Invalid bracket sequence");

    types last_kind = types::number;
    if (terms[0]->get_type() == types::close_bracket || terms[0]->get_type() == types::operation) {throw std::invalid_argument("Expression starts with close bracket or operator");}
    if (terms[0]->get_type() == types::open_bracket) {last_kind = types::open_bracket;}

    for (size_t idx = 1; idx < terms.size(); ++idx) {
      // number
      if (last_kind == types::number) {
        switch (terms[idx]->get_type()) {
          case types::open_bracket:
          case types::number:
            throw std::invalid_argument("Invalid expression");
          case types::close_bracket:
            last_kind = types::close_bracket;
            break;
          case types::operation:
            last_kind = types::operation;
        }
      }
      // operation
      else if (last_kind == types::operation) {
        switch (terms[idx]->get_type()) {
          case types::close_bracket:
          case types::operation:
            throw std::invalid_argument("Invalid expression");
          case types::open_bracket:
            last_kind = types::open_bracket;
            break;
          case types::number:
            last_kind = types::number;
        }
      }
      // close bracket
      else if (last_kind == types::close_bracket) {
        switch (terms[idx]->get_type()) {
          case types::number:
          case types::open_bracket:
            throw std::invalid_argument("Invalid expression");
          case types::operation:
            last_kind = types::operation;
            break;
          case types::close_bracket:
            last_kind = types::close_bracket;
        }
      }
      // open bracket
      else if (last_kind == types::open_bracket) {
        switch (terms[idx]->get_type()) {
          case types::operation:
          case types::close_bracket:
            throw std::invalid_argument("Invalid expression");
          case types::open_bracket:
            last_kind = types::open_bracket;
            break;
          case types::number:
            last_kind = types::number;
        }
      }
    }
    if (terms.top()->get_type() == types::open_bracket || terms.top()->get_type() == types::operation) {
      throw std::invalid_argument("Invalid finishing of expression");
    }
  };

  void to_polish_notation() {
    syntax_check();
    while (polish_notation.size() != 0)
      polish_notation.pop_back();

    Stack<Term*> operators;
    for (size_t idx = 0; idx < terms.size(); ++idx) {
      if (terms[idx]->get_type() == types::number) {polish_notation.push_back(terms[idx]);}
      else if (terms[idx]->get_type() == types::open_bracket) {operators.push(terms[idx]);}
      else if (terms[idx]->get_type() == types::close_bracket) {
        while (!operators.is_empty() && operators.top()->get_type() != types::open_bracket) {
          polish_notation.push_back(operators.top());
          operators.pop();
        }
        if (operators.is_empty())
          throw invalid_argument("Unmatched closing bracket");
        operators.pop();
      }
      else if (terms[idx]->get_type() == types::operation) {
        const Operation* current_operation = static_cast<const Operation*>(terms[idx]);

        while (!operators.is_empty() && operators.top()->get_type() == types::operation) {
          const Operation* stack_operation = static_cast<const Operation*>(operators.top());

          if (stack_operation->get_priority() < current_operation->get_priority()) break;

          polish_notation.push_back(operators.top());
          operators.pop();
        }
        operators.push(terms[idx]);
      }
    }
    while (!operators.is_empty()) {
      if (operators.top()->get_type() == types::open_bracket)
        throw invalid_argument("Unmatched opening bracket");
      polish_notation.push_back(operators.top());
      operators.pop();
    }
  };
  double calculate() {
    expression_to_terms();
    syntax_check();
    to_polish_notation();
    Stack<double> values;
      for (size_t idx = 0; idx < polish_notation.size(); ++idx) {
        if (polish_notation[idx]->get_type() == types::number) {
          const Number* number_term = static_cast<const Number*>(polish_notation[idx]);
          values.push(number_term->get_value());
        }
        else if (polish_notation[idx]->get_type() == types::operation) {
          if (values.size() < 2)
            throw invalid_argument("Not enough operands");
          double right_operand = values.top();
          values.pop();
          double left_operand = values.top();
          values.pop();
          const Operation* operation_term = static_cast<const Operation*>(polish_notation[idx]);

          values.push(operation_term->apply(left_operand, right_operand));
        }
        else {
          throw invalid_argument("Unexpected term in polish notation");
        }
      }
    if (values.size() != 1)
      throw invalid_argument("Invalid polish notation");
    return values.top();
  };
};

#endif //ALGEBRAIC_EXPRESSION_TRANSLATOR_H