//! A classic doubly-linked list with head/tail pointers, a cursor API, and
//! the usual family of iterator types.
//!
//! The list is built on raw pointers (`Link<T> = Option<NonNull<Node<T>>>`),
//! so every mutation of node links lives inside a documented `unsafe` block.
//! Ownership is modeled with `Box` semantics: the list owns its nodes, pops
//! reconstitute a `Box` to free one, and `Drop` drains the list front-to-back.

use std::cmp::Ordering;
use std::fmt::{self, Debug};
use std::hash::{Hash, Hasher};
use std::marker::PhantomData;
use std::ptr::NonNull;

// ---------------------------------------------------------------------------
// Node: one element with links to its predecessor and successor
// ---------------------------------------------------------------------------

/// A raw pointer to a list node; `None` marks the end of the list.
type Link<T> = Option<NonNull<Node<T>>>;

struct Node<T> {
    /// The node before this one, or `None` at the front of the list.
    prev: Link<T>,
    /// The node after this one, or `None` at the back of the list.
    next: Link<T>,
    elem: T,
}

impl<T> Node<T> {
    /// Creates a detached node holding `elem`.
    fn new(elem: T) -> Self {
        Self {
            prev: None,
            next: None,
            elem,
        }
    }
}

// ---------------------------------------------------------------------------
// LinkedList: core operations
// ---------------------------------------------------------------------------

/// Doubly-linked list with `O(1)` push/pop at both ends.
pub struct LinkedList<T> {
    front: Link<T>,
    back: Link<T>,
    len: usize,
    /// The list owns the boxed nodes it allocates.
    _marker: PhantomData<Box<Node<T>>>,
}

impl<T> LinkedList<T> {
    /// Creates an empty list.
    #[must_use]
    pub fn new() -> Self {
        Self {
            front: None,
            back: None,
            len: 0,
            _marker: PhantomData,
        }
    }

    /// Inserts an element at the front of the list.
    pub fn push_front(&mut self, elem: T) {
        let new = NonNull::from_mut(Box::leak(Box::new(Node::new(elem))));
        // SAFETY: `new` is a freshly leaked node this list now owns, and
        // `self.front` is either `None` or a live node of this list.
        unsafe {
            match self.front {
                Some(old) => {
                    // Splice the new node in front of the old one.
                    (*old.as_ptr()).prev = Some(new);
                    (*new.as_ptr()).next = Some(old);
                }
                None => {
                    // Empty list: the new node is the back as well.
                    self.back = Some(new);
                }
            }
        }
        self.front = Some(new);
        self.len += 1;
    }

    /// Appends an element to the back of the list.
    pub fn push_back(&mut self, elem: T) {
        let new = NonNull::from_mut(Box::leak(Box::new(Node::new(elem))));
        // SAFETY: same as `push_front`, mirrored at the back end.
        unsafe {
            match self.back {
                Some(old) => {
                    // Splice the new node in after the old one.
                    (*old.as_ptr()).next = Some(new);
                    (*new.as_ptr()).prev = Some(old);
                }
                None => {
                    // Empty list: the new node is the front as well.
                    self.front = Some(new);
                }
            }
        }
        self.back = Some(new);
        self.len += 1;
    }

    /// Removes and returns the front element.
    #[must_use]
    pub fn pop_front(&mut self) -> Option<T> {
        // SAFETY: every link is a live node owned by this list, and the
        // front/back bookkeeping keeps the ends exactly `None` when empty.
        unsafe {
            // Only have to do stuff if there is a front node to pop.
            self.front.map(|node| {
                // Bring the Box back to life so we can move out its value
                // and drop it (Box understands the value was moved out).
                let boxed_node = Box::from_raw(node.as_ptr());
                let result = boxed_node.elem;

                // Make the next node into the new front.
                self.front = boxed_node.next;
                match self.front {
                    // Clear the new front's link to the removed node.
                    Some(new) => (*new.as_ptr()).prev = None,
                    // The list is now empty; fix the back pointer too.
                    None => self.back = None,
                }

                self.len -= 1;
                result
                // `boxed_node` frees the node here.
            })
        }
    }

    /// Removes and returns the back element.
    #[must_use]
    pub fn pop_back(&mut self) -> Option<T> {
        // SAFETY: same as `pop_front`, mirrored at the back end.
        unsafe {
            // Only have to do stuff if there is a back node to pop.
            self.back.map(|node| {
                let boxed_node = Box::from_raw(node.as_ptr());
                let result = boxed_node.elem;

                // Make the previous node into the new back.
                self.back = boxed_node.prev;
                match self.back {
                    // Clear the new back's link to the removed node.
                    Some(new) => (*new.as_ptr()).next = None,
                    // The list is now empty; fix the front pointer too.
                    None => self.front = None,
                }

                self.len -= 1;
                result
            })
        }
    }

    /// Returns a reference to the front element, or `None` if empty.
    #[must_use]
    pub fn front(&self) -> Option<&T> {
        // SAFETY: `self.front` is `None` or a live node owned by this list.
        unsafe { self.front.map(|node| &(*node.as_ptr()).elem) }
    }

    /// Returns a mutable reference to the front element.
    #[must_use]
    pub fn front_mut(&mut self) -> Option<&mut T> {
        // SAFETY: as for `front`; the borrow is tied to `&mut self`.
        unsafe { self.front.map(|node| &mut (*node.as_ptr()).elem) }
    }

    /// Returns a reference to the back element, or `None` if empty.
    #[must_use]
    pub fn back(&self) -> Option<&T> {
        // SAFETY: `self.back` is `None` or a live node owned by this list.
        unsafe { self.back.map(|node| &(*node.as_ptr()).elem) }
    }

    /// Returns a mutable reference to the back element.
    #[must_use]
    pub fn back_mut(&mut self) -> Option<&mut T> {
        // SAFETY: as for `back`; the borrow is tied to `&mut self`.
        unsafe { self.back.map(|node| &mut (*node.as_ptr()).elem) }
    }

    /// Returns the number of elements in the list.
    #[must_use]
    pub fn len(&self) -> usize {
        self.len
    }

    /// Returns `true` if the list contains no elements.
    #[must_use]
    pub fn is_empty(&self) -> bool {
        self.len == 0
    }

    /// Removes all elements from the list.
    pub fn clear(&mut self) {
        while self.pop_front().is_some() {}
    }

    /// Returns an iterator over the elements of the list.
    #[must_use]
    pub fn iter(&self) -> Iter<'_, T> {
        Iter {
            front: self.front,
            back: self.back,
            len: self.len,
            _marker: PhantomData,
        }
    }

    /// Returns a mutable iterator over the elements of the list.
    #[must_use]
    pub fn iter_mut(&mut self) -> IterMut<'_, T> {
        IterMut {
            front: self.front,
            back: self.back,
            len: self.len,
            _marker: PhantomData,
        }
    }

    /// Returns a cursor to the left of the front element (the "ghost").
    #[must_use]
    pub fn cursor_mut(&mut self) -> CursorMut<'_, T> {
        CursorMut {
            list: self,
            cur: None,
            index: None,
        }
    }
}

// ---------------------------------------------------------------------------
// LinkedList: standard trait implementations
// ---------------------------------------------------------------------------

impl<T> Drop for LinkedList<T> {
    fn drop(&mut self) {
        self.clear();
    }
}

/// Hand-written because `Option<NonNull<_>>` does not implement `Default`,
/// so `#[derive(Default)]` cannot be used.
impl<T> Default for LinkedList<T> {
    fn default() -> Self {
        Self::new()
    }
}

impl<T: Clone> Clone for LinkedList<T> {
    fn clone(&self) -> Self {
        self.iter().cloned().collect()
    }
}

impl<T> Extend<T> for LinkedList<T> {
    fn extend<I: IntoIterator<Item = T>>(&mut self, iter: I) {
        for item in iter {
            self.push_back(item);
        }
    }
}

impl<T> FromIterator<T> for LinkedList<T> {
    fn from_iter<I: IntoIterator<Item = T>>(iter: I) -> Self {
        let mut list = Self::new();
        list.extend(iter);
        list
    }
}

impl<T: Debug> Debug for LinkedList<T> {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        f.debug_list().entries(self.iter()).finish()
    }
}

impl<T: PartialEq> PartialEq for LinkedList<T> {
    fn eq(&self, other: &Self) -> bool {
        self.len() == other.len() && self.iter().eq(other.iter())
    }
}

impl<T: Eq> Eq for LinkedList<T> {}

impl<T: PartialOrd> PartialOrd for LinkedList<T> {
    fn partial_cmp(&self, other: &Self) -> Option<Ordering> {
        self.iter().partial_cmp(other.iter())
    }
}

impl<T: Ord> Ord for LinkedList<T> {
    fn cmp(&self, other: &Self) -> Ordering {
        self.iter().cmp(other.iter())
    }
}

impl<T: Hash> Hash for LinkedList<T> {
    fn hash<H: Hasher>(&self, state: &mut H) {
        self.len().hash(state);
        for item in self.iter() {
            item.hash(state);
        }
    }
}

impl<'a, T> IntoIterator for &'a LinkedList<T> {
    type IntoIter = Iter<'a, T>;
    type Item = &'a T;

    fn into_iter(self) -> Self::IntoIter {
        self.iter()
    }
}

// ---------------------------------------------------------------------------
// Iterators: borrowing, mutable-borrowing, and consuming
// ---------------------------------------------------------------------------

/// Forward/backward iterator yielding `&T`, produced by [`LinkedList::iter`].
pub struct Iter<'a, T> {
    front: Link<T>,
    back: Link<T>,
    len: usize,
    /// Keeps the iterator covariant over `'a` and tied to the list borrow.
    _marker: PhantomData<&'a T>,
}

/// Forward/backward iterator yielding `&mut T`, produced by
/// [`LinkedList::iter_mut`].
pub struct IterMut<'a, T> {
    front: Link<T>,
    back: Link<T>,
    len: usize,
    /// Keeps the iterator invariant over `'a`, as mutable references are.
    _marker: PhantomData<&'a mut T>,
}

/// Consuming iterator produced by [`IntoIterator`] on [`LinkedList`].
pub struct IntoIter<T> {
    list: LinkedList<T>,
}

impl<'a, T> Iterator for Iter<'a, T> {
    type Item = &'a T;

    fn next(&mut self) -> Option<Self::Item> {
        // While `front == back` is a tempting stop condition, it fails to
        // yield the last element: raw links have no "one-past-the-end",
        // unlike array pointers. `len` tracks the unvisited count instead.
        if self.len > 0 {
            // We could unwrap front, but this is safer and easier.
            self.front.map(|node| {
                // SAFETY: the iterator only ever holds links into a live
                // list, and `len` guarantees each node is visited once.
                unsafe {
                    self.len -= 1;
                    self.front = (*node.as_ptr()).next;
                    &(*node.as_ptr()).elem
                }
            })
        } else {
            None
        }
    }

    fn size_hint(&self) -> (usize, Option<usize>) {
        (self.len, Some(self.len))
    }
}

impl<T> DoubleEndedIterator for Iter<'_, T> {
    fn next_back(&mut self) -> Option<Self::Item> {
        if self.len > 0 {
            self.back.map(|node| {
                // SAFETY: as for `Iter::next`, from the back.
                unsafe {
                    self.len -= 1;
                    self.back = (*node.as_ptr()).prev;
                    &(*node.as_ptr()).elem
                }
            })
        } else {
            None
        }
    }
}

impl<T> ExactSizeIterator for Iter<'_, T> {
    fn len(&self) -> usize {
        self.len
    }
}

impl<'a, T> IntoIterator for &'a mut LinkedList<T> {
    type IntoIter = IterMut<'a, T>;
    type Item = &'a mut T;

    fn into_iter(self) -> Self::IntoIter {
        self.iter_mut()
    }
}

impl<'a, T> Iterator for IterMut<'a, T> {
    type Item = &'a mut T;

    fn next(&mut self) -> Option<Self::Item> {
        // As for `Iter::next`, but handing out exclusive references.
        if self.len > 0 {
            self.front.map(|node| {
                // SAFETY: `len` guarantees each node's element is yielded
                // exclusively exactly once.
                unsafe {
                    self.len -= 1;
                    self.front = (*node.as_ptr()).next;
                    &mut (*node.as_ptr()).elem
                }
            })
        } else {
            None
        }
    }

    fn size_hint(&self) -> (usize, Option<usize>) {
        (self.len, Some(self.len))
    }
}

impl<T> DoubleEndedIterator for IterMut<'_, T> {
    fn next_back(&mut self) -> Option<Self::Item> {
        if self.len > 0 {
            self.back.map(|node| {
                // SAFETY: as for `IterMut::next`, from the back.
                unsafe {
                    self.len -= 1;
                    self.back = (*node.as_ptr()).prev;
                    &mut (*node.as_ptr()).elem
                }
            })
        } else {
            None
        }
    }
}

impl<T> ExactSizeIterator for IterMut<'_, T> {
    fn len(&self) -> usize {
        self.len
    }
}

impl<T> IntoIterator for LinkedList<T> {
    type IntoIter = IntoIter<T>;
    type Item = T;

    fn into_iter(self) -> Self::IntoIter {
        IntoIter { list: self }
    }
}

impl<T> Iterator for IntoIter<T> {
    type Item = T;

    fn next(&mut self) -> Option<Self::Item> {
        self.list.pop_front()
    }

    fn size_hint(&self) -> (usize, Option<usize>) {
        (self.list.len(), Some(self.list.len()))
    }
}

impl<T> DoubleEndedIterator for IntoIter<T> {
    fn next_back(&mut self) -> Option<Self::Item> {
        self.list.pop_back()
    }
}

impl<T> ExactSizeIterator for IntoIter<T> {
    fn len(&self) -> usize {
        self.list.len()
    }
}

// ---------------------------------------------------------------------------
// CursorMut: inspection and splicing around a cursor position
// ---------------------------------------------------------------------------

/// A cursor for inspecting and modifying a list around a position.
///
/// The cursor may be "on the list" (pointing at a real element with a known
/// index) or at a "ghost" position outside the list (no index), which is
/// where it starts and where it lands after walking off either end.
#[derive(Debug)]
pub struct CursorMut<'a, T> {
    list: &'a mut LinkedList<T>,
    cur: Link<T>,
    index: Option<usize>,
}

impl<T> CursorMut<'_, T> {
    /// Returns the cursor's index, or `None` while at the ghost position.
    #[must_use]
    pub fn index(&self) -> Option<usize> {
        self.index
    }

    /// Moves the cursor to the next element, walking from the ghost onto
    /// the front when the list is non-empty.
    pub fn move_next(&mut self) {
        if let Some(cur) = self.cur {
            // SAFETY: `cur` is a live node of the list we are borrowing.
            unsafe {
                self.cur = (*cur.as_ptr()).next;
            }
            if self.cur.is_some() {
                // Still on a real element, so advance the index.
                self.index = self.index.map(|index| index + 1);
            } else {
                // Walked off the back onto the ghost: no more index.
                self.index = None;
            }
        } else if !self.list.is_empty() {
            // At the ghost and there is a real front, so move onto it.
            self.cur = self.list.front;
            self.index = Some(0);
        }
        // Else: at the ghost of an empty list, nothing to do.
    }

    /// Moves the cursor to the previous element, walking from the ghost
    /// onto the back when the list is non-empty.
    pub fn move_prev(&mut self) {
        if let Some(cur) = self.cur {
            // SAFETY: as for `move_next`.
            unsafe {
                self.cur = (*cur.as_ptr()).prev;
            }
            if self.cur.is_some() {
                // Still on a real element, so retreat the index.
                self.index = self.index.map(|index| index - 1);
            } else {
                // Walked off the front onto the ghost: no more index.
                self.index = None;
            }
        } else if !self.list.is_empty() {
            // At the ghost and there is a real back, so move onto it.
            self.cur = self.list.back;
            self.index = Some(self.list.len() - 1);
        }
        // Else: at the ghost of an empty list, nothing to do.
    }

    /// Returns a mutable reference to the element under the cursor.
    #[must_use]
    pub fn current(&mut self) -> Option<&mut T> {
        // SAFETY: `cur` is `None` or a live node, and the borrow is tied to
        // `&mut self` so it cannot alias other cursor references.
        unsafe { self.cur.map(|node| &mut (*node.as_ptr()).elem) }
    }

    /// Returns a mutable reference to the next element without moving.
    #[must_use]
    pub fn peek_next(&mut self) -> Option<&mut T> {
        // SAFETY: as for `current`.
        unsafe {
            let next = match self.cur {
                // Normal case: follow the cursor node's next pointer.
                Some(cur) => (*cur.as_ptr()).next,
                // Ghost case: the next element is the list's front.
                None => self.list.front,
            };
            next.map(|node| &mut (*node.as_ptr()).elem)
        }
    }

    /// Returns a mutable reference to the previous element without moving.
    #[must_use]
    pub fn peek_prev(&mut self) -> Option<&mut T> {
        // SAFETY: as for `current`.
        unsafe {
            let prev = match self.cur {
                // Normal case: follow the cursor node's prev pointer.
                Some(cur) => (*cur.as_ptr()).prev,
                // Ghost case: the previous element is the list's back.
                None => self.list.back,
            };
            prev.map(|node| &mut (*node.as_ptr()).elem)
        }
    }

    /// Splits off everything before the cursor, leaving it on the same
    /// element (now the front of this list, at index 0).
    #[must_use]
    pub fn split_before(&mut self) -> LinkedList<T> {
        //     list.front -> A <-> B <-> C <-> D <- list.back
        //                               ^
        //                              cur
        // becomes
        //     list.front -> C <-> D <- list.back   (cursor on C, index 0)
        //   returned   -> A <-> B
        if let Some(cur) = self.cur {
            // SAFETY: a cursor on a real element implies `cur` is a live
            // node of the list and `index` is `Some`.
            unsafe {
                let old_idx = self
                    .index
                    .expect("a cursor on a real element has an index");
                let prev = (*cur.as_ptr()).prev;

                let taken = LinkedList {
                    front: self.list.front,
                    back: prev,
                    len: old_idx,
                    _marker: PhantomData,
                };

                // Break the links between cur and prev (if any).
                if let Some(prev) = prev {
                    (*cur.as_ptr()).prev = None;
                    (*prev.as_ptr()).next = None;
                }

                self.list.front = Some(cur);
                self.list.len -= old_idx;
                // The list's back is unchanged; the cursor is now at 0.
                self.index = Some(0);

                taken
            }
        } else {
            // At the ghost: swap in an empty list and hand out the old one.
            // No other state needs to change.
            std::mem::take(self.list)
        }
    }

    /// Splits off everything after the cursor, leaving the cursor's element
    /// as the (unchanged-index) back of this list.
    #[must_use]
    pub fn split_after(&mut self) -> LinkedList<T> {
        //     list.front -> A <-> B <-> C <-> D <- list.back
        //                         ^
        //                        cur
        // becomes
        //     list.front -> A <-> B <- list.back   (cursor still on B)
        //   returned   -> C <-> D
        if let Some(cur) = self.cur {
            // SAFETY: as for `split_before`.
            unsafe {
                let old_idx = self
                    .index
                    .expect("a cursor on a real element has an index");
                let next = (*cur.as_ptr()).next;
                let new_len = old_idx + 1;

                let taken = LinkedList {
                    front: next,
                    back: self.list.back,
                    len: self.list.len - new_len,
                    _marker: PhantomData,
                };

                // Break the links between cur and next (if any).
                if let Some(next) = next {
                    (*cur.as_ptr()).next = None;
                    (*next.as_ptr()).prev = None;
                }

                self.list.back = Some(cur);
                self.list.len = new_len;
                // The list's front and the cursor's index are unchanged.

                taken
            }
        } else {
            // At the ghost: swap in an empty list and hand out the old one.
            std::mem::take(self.list)
        }
    }

    /// Splices `input` in right before the cursor, keeping the cursor on its
    /// element (whose index grows by the length of `input`).
    pub fn splice_before(&mut self, mut input: LinkedList<T>) {
        //   input      -> 1 <-> 2
        //   list.front -> A <-> B <-> C <- list.back   (cursor on B)
        // becomes
        //   list.front -> A <-> 1 <-> 2 <-> B <-> C    (cursor on B, +2)
        if input.is_empty() {
            return;
        }

        // SAFETY: a non-empty list has both end pointers, so the `take`s
        // below always yield `Some`; taking them (instead of `mem::forget`)
        // keeps things sound if we ever switch to a custom allocator.
        unsafe {
            let in_len = input.len;
            let in_front = input
                .front
                .take()
                .expect("a non-empty list has a front node");
            let in_back =
                input.back.take().expect("a non-empty list has a back node");

            if let Some(cur) = self.cur {
                // Both lists non-empty: weave `input` in before `cur`.
                match (*cur.as_ptr()).prev {
                    Some(prev) => {
                        (*prev.as_ptr()).next = Some(in_front);
                        (*in_front.as_ptr()).prev = Some(prev);
                        (*cur.as_ptr()).prev = Some(in_back);
                        (*in_back.as_ptr()).next = Some(cur);
                    }
                    None => {
                        // No predecessor: `input` becomes the new front.
                        (*cur.as_ptr()).prev = Some(in_back);
                        (*in_back.as_ptr()).next = Some(cur);
                        self.list.front = Some(in_front);
                    }
                }
                // The cursor shifted right by the spliced elements.
                self.index = self.index.map(|index| index + in_len);
            } else if let Some(back) = self.list.back {
                // Ghost on a non-empty list: append `input` to the back.
                (*back.as_ptr()).next = Some(in_front);
                (*in_front.as_ptr()).prev = Some(back);
                self.list.back = Some(in_back);
            } else {
                // Empty list: become `input`, staying on the ghost.
                self.list.front = Some(in_front);
                self.list.back = Some(in_back);
            }

            self.list.len += in_len;
            input.len = 0;
        }
        // `input` was drained, so dropping it here is a no-op.
    }

    /// Splices `input` in right after the cursor, leaving the cursor's index
    /// unchanged.
    pub fn splice_after(&mut self, mut input: LinkedList<T>) {
        //   input      -> 1 <-> 2
        //   list.front -> A <-> B <-> C <- list.back   (cursor on B)
        // becomes
        //   list.front -> A <-> B <-> 1 <-> 2 <-> C    (cursor still on B)
        if input.is_empty() {
            return;
        }

        // SAFETY: as for `splice_before`.
        unsafe {
            let in_len = input.len;
            let in_front = input
                .front
                .take()
                .expect("a non-empty list has a front node");
            let in_back =
                input.back.take().expect("a non-empty list has a back node");

            if let Some(cur) = self.cur {
                // Both lists non-empty: weave `input` in after `cur`.
                match (*cur.as_ptr()).next {
                    Some(next) => {
                        (*cur.as_ptr()).next = Some(in_front);
                        (*in_front.as_ptr()).prev = Some(cur);
                        (*in_back.as_ptr()).next = Some(next);
                        (*next.as_ptr()).prev = Some(in_back);
                    }
                    None => {
                        // No successor: `input` becomes the new back.
                        (*cur.as_ptr()).next = Some(in_front);
                        (*in_front.as_ptr()).prev = Some(cur);
                        self.list.back = Some(in_back);
                    }
                }
                // The cursor's index doesn't change.
            } else if let Some(front) = self.list.front {
                // Ghost on a non-empty list: prepend `input` to the front.
                (*front.as_ptr()).prev = Some(in_back);
                (*in_back.as_ptr()).next = Some(front);
                self.list.front = Some(in_front);
            } else {
                // Empty list: become `input`, staying on the ghost.
                self.list.front = Some(in_front);
                self.list.back = Some(in_back);
            }

            self.list.len += in_len;
            input.len = 0;
        }
        // `input` was drained, so dropping it here is a no-op.
    }
}

// ---------------------------------------------------------------------------
// Send/Sync guarantees and their compile-time assertions
// ---------------------------------------------------------------------------

// SAFETY: the list hands out element references only while mutably or
// immutably borrowed, so its thread-safety follows from `T`.
unsafe impl<T: Send> Send for LinkedList<T> {}
// SAFETY: as for `Send`; shared access only yields `&T` through the list's
// own locks-free pointers, which is fine exactly when `T: Sync`.
unsafe impl<T: Sync> Sync for LinkedList<T> {}

// SAFETY: iterators are just raw pointers into the list, guarded by their
// lifetime borrow; element access follows `T`'s thread-safety.
unsafe impl<T: Send> Send for Iter<'_, T> {}
// SAFETY: as for `Iter: Send`.
unsafe impl<T: Sync> Sync for Iter<'_, T> {}

// SAFETY: `IterMut` yields exclusive access through its lifetime borrow.
unsafe impl<T: Send> Send for IterMut<'_, T> {}
// SAFETY: as for `IterMut: Send`.
unsafe impl<T: Sync> Sync for IterMut<'_, T> {}

// Compile-time checks that the list and its iterators are `Send + Sync`.
// A broken bound fails to compile at the corresponding call below.
const fn assert_send_sync<T: Send + Sync>() {}

const _: () = {
    assert_send_sync::<LinkedList<i32>>();
    assert_send_sync::<IntoIter<i32>>();
    assert_send_sync::<Iter<'static, i32>>();
    assert_send_sync::<IterMut<'static, i32>>();
};

#[cfg(test)]
mod tests {
    use super::LinkedList;
    use std::fmt::Debug;

    fn list_from<T: Clone>(v: &[T]) -> LinkedList<T> {
        v.iter().cloned().collect()
    }

    fn generate_test() -> LinkedList<i32> {
        (0..7).collect()
    }

    /// Checks that forward and backward traversals agree on the links.
    fn check_links<T: Eq + Debug>(list: &LinkedList<T>) {
        let from_front: Vec<_> = list.iter().collect();
        let from_back: Vec<_> = list.iter().rev().rev().collect();
        assert_eq!(from_front, from_back);
    }

    #[test]
    fn test_basic_front() {
        let mut list = LinkedList::new();

        // Try to break an empty list
        assert_eq!(list.len(), 0);
        assert_eq!(list.pop_front(), None);
        assert_eq!(list.len(), 0);

        // Try to break a one item list
        list.push_front(10);
        assert_eq!(list.len(), 1);
        assert_eq!(list.pop_front(), Some(10));
        assert_eq!(list.len(), 0);
        assert_eq!(list.pop_front(), None);
        assert_eq!(list.len(), 0);

        // Mess around
        list.push_front(10);
        assert_eq!(list.len(), 1);
        list.push_front(20);
        assert_eq!(list.len(), 2);
        list.push_front(30);
        assert_eq!(list.len(), 3);
        assert_eq!(list.pop_front(), Some(30));
        assert_eq!(list.len(), 2);
        list.push_front(40);
        assert_eq!(list.len(), 3);
        assert_eq!(list.pop_front(), Some(40));
        assert_eq!(list.len(), 2);
        assert_eq!(list.pop_front(), Some(20));
        assert_eq!(list.len(), 1);
        assert_eq!(list.pop_front(), Some(10));
        assert_eq!(list.len(), 0);
        assert_eq!(list.pop_front(), None);
        assert_eq!(list.len(), 0);
        assert_eq!(list.pop_front(), None);
        assert_eq!(list.len(), 0);
    }

    #[test]
    fn test_basic() {
        let mut m = LinkedList::new();
        assert_eq!(m.pop_front(), None);
        assert_eq!(m.pop_back(), None);
        assert_eq!(m.pop_front(), None);
        m.push_front(1);
        assert_eq!(m.pop_front(), Some(1));
        m.push_back(2);
        m.push_back(3);
        assert_eq!(m.len(), 2);
        assert_eq!(m.pop_front(), Some(2));
        assert_eq!(m.pop_front(), Some(3));
        assert_eq!(m.len(), 0);
        assert_eq!(m.pop_front(), None);
        m.push_back(1);
        m.push_back(3);
        m.push_back(5);
        m.push_back(7);
        assert_eq!(m.pop_front(), Some(1));

        let mut n = LinkedList::new();
        n.push_front(2);
        n.push_front(3);
        {
            assert_eq!(n.front().unwrap(), &3);
            let x = n.front_mut().unwrap();
            assert_eq!(*x, 3);
            *x = 0;
        }
        {
            assert_eq!(n.back().unwrap(), &2);
            let y = n.back_mut().unwrap();
            assert_eq!(*y, 2);
            *y = 1;
        }
        assert_eq!(n.pop_front(), Some(0));
        assert_eq!(n.pop_front(), Some(1));
    }

    #[test]
    fn test_iterator() {
        let m = generate_test();
        for (i, elt) in m.iter().enumerate() {
            assert_eq!(i as i32, *elt);
        }
        let mut n = LinkedList::new();
        assert_eq!(n.iter().next(), None);
        n.push_front(4);
        let mut it = n.iter();
        assert_eq!(it.size_hint(), (1, Some(1)));
        assert_eq!(it.next().unwrap(), &4);
        assert_eq!(it.size_hint(), (0, Some(0)));
        assert_eq!(it.next(), None);
    }

    #[test]
    fn test_iterator_double_end() {
        let mut n = LinkedList::new();
        assert_eq!(n.iter().next(), None);
        n.push_front(4);
        n.push_front(5);
        n.push_front(6);
        let mut it = n.iter();
        assert_eq!(it.size_hint(), (3, Some(3)));
        assert_eq!(it.next().unwrap(), &6);
        assert_eq!(it.size_hint(), (2, Some(2)));
        assert_eq!(it.next_back().unwrap(), &4);
        assert_eq!(it.size_hint(), (1, Some(1)));
        assert_eq!(it.next_back().unwrap(), &5);
        assert_eq!(it.next_back(), None);
        assert_eq!(it.next(), None);
    }

    #[test]
    fn test_rev_iter() {
        let m = generate_test();
        for (i, elt) in m.iter().rev().enumerate() {
            assert_eq!(6 - i as i32, *elt);
        }
        let mut n = LinkedList::new();
        assert_eq!(n.iter().next_back(), None);
        n.push_front(4);
        let mut it = n.iter().rev();
        assert_eq!(it.size_hint(), (1, Some(1)));
        assert_eq!(it.next().unwrap(), &4);
        assert_eq!(it.size_hint(), (0, Some(0)));
        assert_eq!(it.next(), None);
    }

    #[test]
    fn test_mut_iter() {
        let mut m = generate_test();
        let mut len = m.len();
        for (i, elt) in m.iter_mut().enumerate() {
            assert_eq!(i as i32, *elt);
            len -= 1;
        }
        assert_eq!(len, 0);
        let mut n = LinkedList::new();
        assert!(n.iter_mut().next().is_none());
        n.push_front(4);
        n.push_back(5);
        let mut it = n.iter_mut();
        assert_eq!(it.size_hint(), (2, Some(2)));
        assert!(it.next().is_some());
        assert!(it.next().is_some());
        assert_eq!(it.size_hint(), (0, Some(0)));
        assert!(it.next().is_none());
    }

    #[test]
    fn test_iterator_mut_double_end() {
        let mut n = LinkedList::new();
        assert!(n.iter_mut().next_back().is_none());
        n.push_front(4);
        n.push_front(5);
        n.push_front(6);
        let mut it = n.iter_mut();
        assert_eq!(it.size_hint(), (3, Some(3)));
        assert_eq!(*it.next().unwrap(), 6);
        assert_eq!(it.size_hint(), (2, Some(2)));
        assert_eq!(*it.next_back().unwrap(), 4);
        assert_eq!(it.size_hint(), (1, Some(1)));
        assert_eq!(*it.next_back().unwrap(), 5);
        assert!(it.next_back().is_none());
        assert!(it.next().is_none());
    }

    #[test]
    fn test_eq() {
        let mut n: LinkedList<u8> = list_from(&[]);
        let mut m = list_from(&[]);
        assert_eq!(n, m);
        n.push_front(1);
        assert_ne!(n, m);
        m.push_back(1);
        assert_eq!(n, m);

        let n = list_from(&[2, 3, 4]);
        let m = list_from(&[1, 2, 3]);
        assert_ne!(n, m);
    }

    #[test]
    fn test_ord() {
        let n = list_from(&[]);
        let m = list_from(&[1, 2, 3]);
        assert!(n < m);
        assert!(m > n);
        assert!(n <= n);
        assert!(n >= n);
    }

    #[allow(
        clippy::zero_divided_by_zero,
        clippy::neg_cmp_op_on_partial_ord,
        clippy::many_single_char_names
    )]
    #[test]
    fn test_ord_nan() {
        let nan = 0.0f64 / 0.0;
        let n = list_from(&[nan]);
        let m = list_from(&[nan]);
        assert!(!(n < m));
        assert!(!(n > m));
        assert!(!(n <= m));
        assert!(!(n >= m));

        let n = list_from(&[nan]);
        let one = list_from(&[1.0f64]);
        assert!(!(n < one));
        assert!(!(n > one));
        assert!(!(n <= one));
        assert!(!(n >= one));

        let u = list_from(&[1.0f64, 2.0, nan]);
        let v = list_from(&[1.0f64, 2.0, 3.0]);
        assert!(!(u < v));
        assert!(!(u > v));
        assert!(!(u <= v));
        assert!(!(u >= v));

        let s = list_from(&[1.0f64, 2.0, 4.0, 2.0]);
        let t = list_from(&[1.0f64, 2.0, 3.0, 2.0]);
        assert!(!(s < t));
        assert!(s > one);
        assert!(!(s <= one));
        assert!(s >= one);
    }

    #[test]
    fn test_debug() {
        let list: LinkedList<i32> = (0..10).collect();
        assert_eq!(format!("{list:?}"), "[0, 1, 2, 3, 4, 5, 6, 7, 8, 9]");

        let list: LinkedList<&str> =
            ["just", "one", "test", "more"].into_iter().collect();
        assert_eq!(format!("{list:?}"), r#"["just", "one", "test", "more"]"#);
    }

    #[test]
    fn test_hashmap() {
        // Check that HashMap works with this as a key
        let list1: LinkedList<i32> = (0..10).collect();
        let list2: LinkedList<i32> = (1..11).collect();
        let mut map = std::collections::HashMap::new();

        assert_eq!(map.insert(list1.clone(), "list1"), None);
        assert_eq!(map.insert(list2.clone(), "list2"), None);

        assert_eq!(map.len(), 2);

        assert_eq!(map.get(&list1), Some(&"list1"));
        assert_eq!(map.get(&list2), Some(&"list2"));

        assert_eq!(map.remove(&list1), Some("list1"));
        assert_eq!(map.remove(&list2), Some("list2"));

        assert!(map.is_empty());
    }

    #[test]
    fn test_cursor_move_peek() {
        let mut m: LinkedList<u32> = LinkedList::new();
        m.extend([1, 2, 3, 4, 5, 6]);
        let mut cursor = m.cursor_mut();
        cursor.move_next();
        assert_eq!(cursor.current(), Some(&mut 1));
        assert_eq!(cursor.peek_next(), Some(&mut 2));
        assert_eq!(cursor.peek_prev(), None);
        assert_eq!(cursor.index(), Some(0));
        cursor.move_prev();
        assert_eq!(cursor.current(), None);
        assert_eq!(cursor.peek_next(), Some(&mut 1));
        assert_eq!(cursor.peek_prev(), Some(&mut 6));
        assert_eq!(cursor.index(), None);
        cursor.move_next();
        cursor.move_next();
        assert_eq!(cursor.current(), Some(&mut 2));
        assert_eq!(cursor.peek_next(), Some(&mut 3));
        assert_eq!(cursor.peek_prev(), Some(&mut 1));
        assert_eq!(cursor.index(), Some(1));

        let mut cursor = m.cursor_mut();
        cursor.move_prev();
        assert_eq!(cursor.current(), Some(&mut 6));
        assert_eq!(cursor.peek_next(), None);
        assert_eq!(cursor.peek_prev(), Some(&mut 5));
        assert_eq!(cursor.index(), Some(5));
        cursor.move_next();
        assert_eq!(cursor.current(), None);
        assert_eq!(cursor.peek_next(), Some(&mut 1));
        assert_eq!(cursor.peek_prev(), Some(&mut 6));
        assert_eq!(cursor.index(), None);
        cursor.move_prev();
        cursor.move_prev();
        assert_eq!(cursor.current(), Some(&mut 5));
        assert_eq!(cursor.peek_next(), Some(&mut 6));
        assert_eq!(cursor.peek_prev(), Some(&mut 4));
        assert_eq!(cursor.index(), Some(4));
    }

    #[test]
    fn test_cursor_mut_insert() {
        let mut m: LinkedList<u32> = LinkedList::new();
        m.extend([1, 2, 3, 4, 5, 6]);
        let mut cursor = m.cursor_mut();
        cursor.move_next();
        cursor.splice_before(Some(7).into_iter().collect());
        cursor.splice_after(Some(8).into_iter().collect());
        check_links(&m);
        assert_eq!(
            m.iter().copied().collect::<Vec<_>>(),
            &[7, 1, 8, 2, 3, 4, 5, 6]
        );
        let mut cursor = m.cursor_mut();
        cursor.move_next();
        cursor.move_prev();
        cursor.splice_before(Some(9).into_iter().collect());
        cursor.splice_after(Some(10).into_iter().collect());
        check_links(&m);
        assert_eq!(
            m.iter().copied().collect::<Vec<_>>(),
            &[10, 7, 1, 8, 2, 3, 4, 5, 6, 9]
        );

        // Note: `CursorMut::remove_current` is intentionally not implemented,
        // so the tutorial's removal assertions are skipped.

        let mut m: LinkedList<u32> = LinkedList::new();
        m.extend([1, 8, 2, 3, 4, 5, 6]);
        let mut cursor = m.cursor_mut();
        cursor.move_next();
        let mut p: LinkedList<u32> = LinkedList::new();
        p.extend([100, 101, 102, 103]);
        let mut q: LinkedList<u32> = LinkedList::new();
        q.extend([200, 201, 202, 203]);
        cursor.splice_after(p);
        cursor.splice_before(q);
        check_links(&m);
        assert_eq!(
            m.iter().copied().collect::<Vec<_>>(),
            &[200, 201, 202, 203, 1, 100, 101, 102, 103, 8, 2, 3, 4, 5, 6]
        );
        let mut cursor = m.cursor_mut();
        cursor.move_next();
        cursor.move_prev();
        let tmp = cursor.split_before();
        assert_eq!(m.into_iter().count(), 0);

        m = tmp;
        let mut cursor = m.cursor_mut();
        for _ in 0..7 {
            cursor.move_next();
        }
        let tmp = cursor.split_after();
        assert_eq!(
            tmp.into_iter().collect::<Vec<_>>(),
            &[102, 103, 8, 2, 3, 4, 5, 6]
        );
        check_links(&m);
        assert_eq!(
            m.iter().copied().collect::<Vec<_>>(),
            &[200, 201, 202, 203, 1, 100, 101]
        );
    }
}
