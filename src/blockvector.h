#ifndef BLOCKVECTOR_H
#define BLOCKVECTOR_H


/**
 * @brief Stores fixed size blocks of data.
 */
class BlockVector
{
public:
    BlockVector(int blockSize);
    BlockVector(const BlockVector &other);
    virtual ~BlockVector();


    void clear();
    bool isEmpty() const;

    void *last() const;
    void *first() const;

    void append(void *data);

    void *getAt(int idx) const;

    int size() const;

    BlockVector mid(int startIdx, int count = -1);


    BlockVector &operator =(const BlockVector &other);
    void *operator [] (int idx) const;


private:
    void ensureSize(int entries);

private:
    int m_blockSize;    //!< Size of each entry in bytes
    char *m_data;
    int m_count;   //!< Number of entries used.
    int m_maxEntries;   //!< Max number of entries that m_data can hold
};

#endif // BLOCKVECTOR_H
