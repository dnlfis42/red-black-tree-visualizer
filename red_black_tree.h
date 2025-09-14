#pragma once

struct RedBlackTreeNode
{
private:
	using Node = RedBlackTreeNode;
	using NodePtr = Node*;
public:
	RedBlackTreeNode() : left(nullptr), parent(nullptr), right(nullptr), value(0), is_black(false), is_nil(false) {}

	explicit RedBlackTreeNode(const int VALUE) : left(nullptr), parent(nullptr), right(nullptr), value(VALUE), is_black(false), is_nil(false) {}

	RedBlackTreeNode(const RedBlackTreeNode&) = delete;

	RedBlackTreeNode& operator=(const RedBlackTreeNode&) = delete;
public:
	NodePtr left;
	NodePtr parent;
	NodePtr right;

	int value;

	bool is_black;
	bool is_nil;
};

class RedBlackTreeIterator
{
private:
	using Node = RedBlackTreeNode;
	using NodePtr = Node*;
	using Iterator = RedBlackTreeIterator;
public:
	RedBlackTreeIterator() = default;

	explicit RedBlackTreeIterator(NodePtr node) : _ptr(node) {}

	int& operator*() const noexcept
	{
		return _ptr->value;
	}

	NodePtr operator->() const noexcept
	{
		return _ptr;
	}

	Iterator& operator++()
	{
		if (_ptr->right->is_nil)
		{
			while (!(_ptr->parent->left == _ptr))
			{
				_ptr = _ptr->parent;
			}
			_ptr = _ptr->parent;
		}
		else
		{
			_ptr = _ptr->right;
			while (!_ptr->left->is_nil)
			{
				_ptr = _ptr->left;
			}
		}
		return *this;
	}

	Iterator operator++(int)
	{
		Iterator tmp = *this;
		++(*this);
		return tmp;
	}

	bool operator==(const Iterator& other) const noexcept
	{
		return _ptr == other._ptr;
	}

	bool operator !=(const Iterator& other) const noexcept
	{
		return !(*this == other);
	}
private:
	NodePtr _ptr;
};

class RedBlackTree
{
private:
	using Node = RedBlackTreeNode;
	using NodePtr = Node*;
	using Iterator = RedBlackTreeIterator;
public:
	explicit RedBlackTree() : _head(new Node), _size(0)
	{
		NodePtr nil_node = new Node;
		nil_node->is_black = true;
		nil_node->is_nil = true;

		_head->left = nil_node;
		_head->right = nil_node; // nil node 관리
		_head->is_black = true; // 로직상 필요한지 잘 모르겠음
	}

	~RedBlackTree()
	{
		Clear();
		delete _head->right;
		delete _head;
	}
public: // Iterators
	Iterator Begin() const
	{
		NodePtr begin = _head;
		while (!begin->left->is_nil)
		{
			begin = begin->left;
		}
		return Iterator(begin);
	}

	Iterator End() const
	{
		return Iterator(_head);
	}
public: // Capacity
	bool Empty() const noexcept
	{
		return _size == 0;
	}

	int Size() const noexcept
	{
		return _size;
	}
public: // Modifiers
	void Clear()
	{
		if (!_head->left->is_nil)
		{
			_Clear(_head->left);
		}
	}
private:
	void _Clear(NodePtr node)
	{
		if (!node->left->is_nil)
		{
			_Clear(node->left);
		}
		if (!node->right->is_nil)
		{
			_Clear(node->right);
		}
		delete node;
		--_size;
	}
public:
	Iterator Insert(const int VALUE)
	{
		NodePtr old_leaf = _head;
		NodePtr child = _head->left;
		bool is_left = true;
		while (!child->is_nil)
		{
			old_leaf = child;
			if (child->value > VALUE) // 좌측으로 타고 내려가야함
			{
				child = child->left;
				is_left = true;
			}
			else if (child->value == VALUE)
			{
				return End();
			}
			else
			{
				child = child->right;
				is_left = false;
			}
		}

		NodePtr new_leaf = new Node(VALUE);
		new_leaf->left = _head->right; // nil node
		new_leaf->parent = old_leaf;
		if (is_left)
		{
			old_leaf->left = new_leaf;
		}
		else
		{
			old_leaf->right = new_leaf;
		}
		new_leaf->right = _head->right; // nil node

		if (!old_leaf->is_black) // 부모: red
		{
			_BalanceInsert(new_leaf);
		}
		_head->left->is_black = true; // root -> black

		++_size;
		return Iterator(new_leaf);
	}
private:
	void _BalanceInsert(NodePtr node) const noexcept // node: red
	{
		NodePtr parent = node->parent;
		NodePtr grandparent;
		NodePtr uncle;
		if (!parent->is_black) // 부모: red
		{
			grandparent = parent->parent; // 할아버지: black
			if (grandparent->left == parent) // 부모: left
			{
				uncle = grandparent->right;
			}
			else // 부모: right
			{
				uncle = grandparent->left;
			}

			if (!uncle->is_black) // 삼촌: red
			{
				parent->is_black = true;
				uncle->is_black = true;
				grandparent->is_black = false;
				_BalanceInsert(grandparent);
			}
			else // 삼촌: black
			{
				if (grandparent->left == parent) // 부모: left
				{
					if (parent->left == node) // node: left
					{
						grandparent = _RotateClockwise(grandparent); // -> parent
					}
					else // node: right
					{
						parent = _RotateAntiClockwise(parent); // -> node
						grandparent = _RotateClockwise(grandparent); // -> node
					}
					grandparent->right->is_black = false;
				}
				else // 부모: right
				{
					if (parent->left == node) // node: left
					{
						parent = _RotateClockwise(parent); // -> node
						grandparent = _RotateAntiClockwise(grandparent); // -> node
					}
					else // node: right
					{
						grandparent = _RotateAntiClockwise(grandparent); // -> parent
					}
					grandparent->left->is_black = false;
				}
				grandparent->is_black = true; // node: black
			}
		}
	}
public:
	Iterator Erase(const int VAL) noexcept
	{
		NodePtr target = _head->left;
		while (!target->is_nil)
		{
			if (target->value > VAL)
			{
				target = target->left;
			}
			else if (target->value == VAL)
			{
				break;
			}
			else
			{
				target = target->right;
			}
		}

		if (!target->is_nil)
		{
			Iterator next = Iterator(target);
			++next;

			bool is_target_left = (target->parent->left == target);
			NodePtr delete_node;
			NodePtr child_node;

			if (target->left->is_nil)
			{
				delete_node = target;
				child_node = target->right;
			}
			else
			{
				delete_node = target->left;
				while (!delete_node->right->is_nil)
				{
					delete_node = delete_node->right;
				}
				child_node = delete_node->left;

				int temp = target->value;
				target->value = delete_node->value;
				delete_node->value = temp;
			}

			child_node->parent = delete_node->parent;
			if (delete_node->parent->left == delete_node)
			{
				delete_node->parent->left = child_node;
			}
			else
			{
				delete_node->parent->right = child_node;
			}

			if (delete_node->is_black)
			{
				_BalanceErase(child_node);
			}

			delete delete_node;
			--_size;
			return next;
		}
		return End();
	}
private:
	void _BalanceErase(NodePtr node)
	{
		if (!node->is_black || node == _head->left) // 본인 red || 본인 root
		{
			node->is_black = true;
			return;
		}
		// 본인 black
		NodePtr p = node->parent;
		NodePtr s;
		if (p->left == node) // 본인 left
		{
			s = p->right;
			if (!s->is_black) // 형제 red
			{
				p = _RotateAntiClockwise(p);
				p->is_black = true;
				p->left->is_black = false;
				_BalanceErase(node);
			}
			else // 형제 black
			{
				if (s->left->is_black) // 형제 왼쪽 자식 black
				{
					if (s->right->is_black) // 형제 오른쪽 자식 black
					{
						s->is_black = false; // 형제 red
						_BalanceErase(p);
					}
					else // 형제 오른쪽 자식 red
					{
						p = _RotateAntiClockwise(p); // s
						p->is_black = p->left->is_black;
						p->left->is_black = true;
						p->right->is_black = true;
					}
				}
				else // 형제 왼쪽 자식 red
				{
					s = _RotateClockwise(s); // sl
					p = _RotateAntiClockwise(p); // sl
					p->is_black = p->left->is_black;
					p->left->is_black = true;
				}
			}
		}
		else // 본인 right
		{
			s = p->left;
			if (!s->is_black) // 형제 red
			{
				p = _RotateClockwise(p);
				p->is_black = true;
				p->right->is_black = false;
				_BalanceErase(node);
			}
			else // 형제 black
			{
				if (s->right->is_black) // 형제 오른쪽 자식 black
				{
					if (s->left->is_black) // 형제 왼쪽 자식 black
					{
						s->is_black = false;
						_BalanceErase(p);
					}
					else // 형제 왼쪽 자식 red
					{
						p = _RotateClockwise(p); // s
						p->is_black = p->right->is_black;
						p->right->is_black = true;
						p->left->is_black = true;
					}
				}
				else // 형제 오른쪽 자식 red
				{
					s = _RotateAntiClockwise(s); // sr
					p = _RotateClockwise(p); // sr
					p->is_black = p->right->is_black;
					p->right->is_black = true;
				}
			}
		}
	}
public: // Lookup
	Iterator Find(const int VALUE) const
	{
		NodePtr candidate = _head->left;
		while (!candidate->is_nil)
		{
			if (candidate->value > VALUE) // 좌측으로 타고 내려가야함
			{
				candidate = candidate->left;
			}
			else if (candidate->value == VALUE)
			{
				return Iterator(candidate);
			}
			else
			{
				candidate = candidate->right;
			}
		}
		return End();
	}

	NodePtr Root() const noexcept
	{
		return _head->left;
	}
private:
	NodePtr _RotateClockwise(NodePtr node) const noexcept
	{
		NodePtr p = node->parent;
		NodePtr _nodes = node->left;
		NodePtr lr = _nodes->right;

		_nodes->parent = p;
		if (p->left == node)
		{
			p->left = _nodes;
		}
		else
		{
			p->right = _nodes;
		}
		_nodes->right = node;
		node->parent = _nodes;

		lr->parent = node;
		node->left = lr;

		return _nodes;
	}

	NodePtr _RotateAntiClockwise(NodePtr node) const noexcept
	{
		NodePtr p = node->parent;
		NodePtr r = node->right;
		NodePtr rl = r->left;

		r->parent = p;
		if (p->left == node)
		{
			p->left = r;
		}
		else
		{
			p->right = r;
		}
		r->left = node;
		node->parent = r;

		rl->parent = node;
		node->right = rl;

		return r;
	}
private:
	NodePtr _head;
	int _size;
};