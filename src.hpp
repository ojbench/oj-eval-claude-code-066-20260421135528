#ifndef SRC_HPP
#define SRC_HPP

#include <stdexcept>
#include <initializer_list>
#include <typeinfo>
#include <utility>

namespace sjtu {

class any_ptr {
 public:
  any_ptr() : ctrl_(nullptr), ptr_(nullptr) {}

  any_ptr(const any_ptr &other) : ctrl_(other.ctrl_), ptr_(other.ptr_) {
    if (ctrl_) ++ctrl_->count;
  }

  template <class T>
  any_ptr(T *ptr) { adopt<T>(ptr); }

  ~any_ptr() { release(); }

  any_ptr &operator=(const any_ptr &other) {
    if (this == &other) return *this;
    release();
    ctrl_ = other.ctrl_;
    ptr_ = other.ptr_;
    if (ctrl_) ++ctrl_->count;
    return *this;
  }

  template <class T>
  any_ptr &operator=(T *ptr) {
    release();
    adopt<T>(ptr);
    return *this;
  }

  template <class T>
  T &unwrap() {
    if (!ctrl_ || ctrl_->tag != type_tag<T>()) throw std::bad_cast();
    return *static_cast<T *>(ptr_);
  }

  template <class T>
  const T &unwrap() const {
    if (!ctrl_ || ctrl_->tag != type_tag<T>()) throw std::bad_cast();
    return *static_cast<const T *>(ptr_);
  }

 private:
  struct Control {
    void (*deleter)(void *) = nullptr;
    const void *tag = nullptr;
    std::size_t count = 1;
  };

  Control *ctrl_ = nullptr;
  void *ptr_ = nullptr;

  template <class T>
  static const void *type_tag() {
    static const int x = 0; // unique address per T
    return &x;
  }

  template <class T>
  static void delete_t(void *p) {
    delete static_cast<T *>(p);
  }

  void release() {
    if (!ctrl_) return;
    if (--ctrl_->count == 0) {
      ctrl_->deleter(ptr_);
      delete ctrl_;
    }
    ctrl_ = nullptr;
    ptr_ = nullptr;
  }

  template <class T>
  void adopt(T *p) {
    if (!p) {
      ctrl_ = nullptr;
      ptr_ = nullptr;
      return;
    }
    ctrl_ = new Control{&delete_t<T>, type_tag<T>(), 1};
    ptr_ = static_cast<void *>(p);
  }
};

template <class T>
any_ptr make_any_ptr(const T &t) { return any_ptr(new T(t)); }

template <class T, class... Args>
any_ptr make_any_ptr(Args &&...args) {
  return any_ptr(new T(std::forward<Args>(args)...));
}

template <class T, class U, class... Args>
any_ptr make_any_ptr(std::initializer_list<U> il, Args &&...args) {
  return any_ptr(new T(il, std::forward<Args>(args)...));
}

}  // namespace sjtu

#endif
