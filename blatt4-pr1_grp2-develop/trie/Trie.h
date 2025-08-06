/*
 * Trie.h
 *
 *  Created on: 17.09.2020
 *      Author: Max Fischer
 */

#ifndef SRC_TRIE_H_
#define SRC_TRIE_H_

#include <iostream>
#include <stack>

using namespace std;

template <class T, class E=char>
class Trie {
public:
	typedef basic_string<E> key_type; //string=basic_string<char>
	typedef T mapped_type;
	typedef pair<const key_type, mapped_type> value_type;

       private:
        class Node {
         public:
          virtual void printOn(ostream& ostr, int depth) const = 0;
          virtual ~Node()= default;
        };

        class InnerNode : public Node{
         public:
          map<E, Node*> pointersToOtherValues;

          void printOn(ostream& ostr, int depth = 0) const { //printOn const gemacht
            //hier dann die Rekursion
            //durch alle Eintraege in der Map muss rekursiv gegangen werden

            typename map<E, Node*>::const_iterator it; //const_iterator wird benoetigt da unsere map nicht als const angegeben ist

            for(it = pointersToOtherValues.begin(); it != pointersToOtherValues.end(); ++it){
              if (it->first == '\0') {
                it->second->printOn(ostr, depth);
              } else {
                ostr << string(depth, ' ');
                ostr << it->first;
                ostr << "\n";
                depth += 2;
                it->second->printOn(ostr, depth);  // naechster Knoten
                depth -= 2;
              }
            }
          }

          void insert(const key_type key, mapped_type value) {
            typename map<E,Node*>::iterator it;
            it = pointersToOtherValues.find(key[0]);
            if(key.empty()){
              if (it != pointersToOtherValues.end()){
                Leaf *pToExistingLeaf = (Leaf*) it->second;
                delete pToExistingLeaf;
                this->pointersToOtherValues.erase('\0'); //hier rausloeschen falls vorhanden
              }
              Leaf *plastNode = new Leaf(value);
              this->pointersToOtherValues.insert(pair<E, Node*>('\0', plastNode));
              return;
            }
            if(it == pointersToOtherValues.end()){
              auto *pNextElement = new InnerNode(); //hier noch auto eingefuegt
              it = pointersToOtherValues.insert(pair<E, Node*>(key[0], pNextElement)).first;
            }
            auto *nextElement = (InnerNode*)it->second;
            nextElement->insert(key.substr(1, key.length()), value);
          }

          void erase(const key_type& value){
            typename map<E,Node*>::iterator it;
            it = pointersToOtherValues.find(value[0]);
            if(it == this->pointersToOtherValues.end()) {
              //fehler beim entfernen es gibt nix zum entfernen
              return ;
            }
            if(value.empty()){
              delete it->second; // hier noch das Blatt entfernen
              this->pointersToOtherValues.erase('\0');
              return;
            }
            auto *nextElement = (InnerNode*)it->second;
            nextElement->erase(value.substr(1, value.length()));

            if(nextElement->pointersToOtherValues.empty()){
              this->pointersToOtherValues.erase(value[0]);
              delete nextElement;
            }

          }

          void clear(){
            typename map<E, Node*>::iterator it;
            for(it = pointersToOtherValues.begin(); it != pointersToOtherValues.end(); ++it){
              if (it->first == '\0') {
                delete it->second;
              }
              else {
                auto* nodeToDelete = (InnerNode*)it->second;
                nodeToDelete->clear();
                delete nodeToDelete;
              }
            }
          }

          ~InnerNode(){
            this->pointersToOtherValues.clear();
          }

        };

        class Leaf : public Node{
         public:
          mapped_type value;
          explicit Leaf(mapped_type leafValue): value(leafValue) {};
          void printOn(ostream& ostr, int depth) const {
            ostr << string(depth, ' ') << ":" << value << "\n";
          }
          ~Leaf()= default;
        };

        InnerNode root;

       public:
	class TrieIterator {
                friend Trie;
		typedef TrieIterator iterator;
                void slideLeft(map<E,Node*>& currentMap){
                  typename map<E,Node*>::iterator it;
                  it = currentMap.begin();

                  if(it != currentMap.end()){
                    iteratorStack.push(pair<typename map<E,Node*>::iterator, typename map<E,Node*>::iterator>(it, currentMap.end()));
                    if(it->first == '\0'){
                      //blatt gefunden
                      return;
                    }
                    auto *ptoNextInnerNode = (InnerNode*) it->second;
                    slideLeft(ptoNextInnerNode->pointersToOtherValues);
                  }

                }

	public:
                stack<pair<typename map<E,Node*>::iterator, typename map<E,Node*>::iterator>> iteratorStack;

		TrieIterator() = default;

		value_type operator *() {
                  stack<pair<typename map<E,Node*>::iterator, typename map<E,Node*>::iterator>> copyOfIteratorStack = iteratorStack;
                  Leaf* ptocurrentMappedType = (Leaf*)copyOfIteratorStack.top().first->second;

                  mapped_type leafOfCurrentIteratorPlace = ptocurrentMappedType->value;
                  string key;
                  copyOfIteratorStack.pop(); //um den string terminator los zu werden
                  while(copyOfIteratorStack.size() != 0){
                    key += copyOfIteratorStack.top().first->first;
                    copyOfIteratorStack.pop();
                  }
                  reverse(key.begin(), key.end());
                  key_type keyOfCurrentIteratorPlace = key;
                  value_type result = pair<key_type, mapped_type>(keyOfCurrentIteratorPlace, leafOfCurrentIteratorPlace);
                  return result;
		}

		bool operator !=(const iterator& rhs) const {
                    return this->iteratorStack != rhs.iteratorStack;
 		}

		bool operator ==(const iterator& rhs) const {
                    return this->iteratorStack == rhs.iteratorStack;
		}

		iterator& operator ++() {

                  typename map<E,Node*>::iterator it;
                  it = iteratorStack.top().first;
                  it.operator++();
                  while(it == iteratorStack.top().second){
                    //Stack abbauen
                    iteratorStack.pop();
                    if(iteratorStack.empty()){
                      //es gibt keine weiteren Elemente das Ende wurde erreicht
                      return *this;
                    }
                    it = iteratorStack.top().first;
                    it.operator++();

                  }
                  //Unterschiede Stack wieder aufbauen
                  //altes Element entfernen
                  auto newTopOfStack = pair<typename map<E,Node*>::iterator, typename map<E,Node*>::iterator>(it, iteratorStack.top().second);
                  iteratorStack.pop();
                  iteratorStack.push(newTopOfStack);
                  //jetzt neu aufbauen
                  auto* ptoCurrentInnerNode = (InnerNode*)it->second;
                  slideLeft(ptoCurrentInnerNode->pointersToOtherValues);
                  return *this;
		}

		iterator operator ++(int) { // postfix operator, dummy parameter
                  iterator clone(*this);
                  operator ++();
                  return clone;
		}
	};

	Trie() : root() {};

	~Trie() {
          this->root.clear();
        }

	typedef TrieIterator iterator;

	bool empty() const {
	    return this->root.pointersToOtherValues.empty();
	}

	void insert(const value_type& value) { //Default-Value hierfür
            this->root.insert(value.first, value.second);
	}

	void erase(const key_type& value) {
          this->root.erase(value);
	}

	void clear() {
          this->root.clear();
          this->root.pointersToOtherValues.clear();
	}

	iterator find(const key_type& testElement) {
            for(TrieIterator trieIterator = begin(); trieIterator != end(); ++trieIterator){
              const key_type currentKey = trieIterator.operator*().first;
              if(testElement.compare(currentKey) == 0){
                return trieIterator;
              }
            }
	    return iterator();
	}

	iterator begin() {
            TrieIterator begin;
            begin.slideLeft(root.pointersToOtherValues);
            return begin;
	}

	iterator end() {
	    return iterator();
	}

	void printOn(ostream& ostr) const {
          this->root.printOn(ostr);
	}


};

template <class T, class E>
ostream& operator << (ostream& ostr, const Trie<T,E>& trie)     {trie.printOn(ostr); return ostr;}




#endif /* SRC_TRIE_H_ */
