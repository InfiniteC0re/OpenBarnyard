#include "ToshiPCH.h"
#include "TFreeList.h"

//-----------------------------------------------------------------------------
// Enables memory debugging.
// Note: Should be the last include!
//-----------------------------------------------------------------------------
#include "Core/TMemoryDebugOn.h"

TOSHI_NAMESPACE_START

// $Barnyard: FUNCTION 006c1840
TFreeList::TFreeList( TUINT a_uiItemSize, TINT a_iInitialSize, TINT a_iGrowSize, const TCHAR* a_pchName )
{
	m_uiItemSize  = a_uiItemSize;
	m_iCapacity   = 0;
	m_pMemoryHeap = TNULL;
	TASSERT( m_iGrowSize >= 0 );
	TASSERT( a_iInitialSize >= 0 );
	SetGrowSize( a_iGrowSize );
	m_iCapacity  = a_iInitialSize;
	m_pPrevList  = ms_pLastList;
	ms_pLastList = this;
}

// $Barnyard: FUNCTION 006c18b0
TFreeList::Node* TFreeList::Allocate( TINT a_iNumber, TINT a_iSize )
{
	TASSERT( a_iNumber > 0 );
	m_iCapacity += a_iNumber;

	Node* pNewNode = TREINTERPRETCAST( Node*, TMalloc( a_iNumber * a_iSize + sizeof( Node ), m_pMemoryHeap ) );

	pNewNode->pNext  = m_RootNode.pNext;
	m_RootNode.pNext = pNewNode;

	auto  pData = pNewNode + 1;
	Node* pNext = TNULL;

	for ( TINT i = a_iNumber - 1; i != 0; i-- )
	{
		pData->pNext = pNext;
		pNext        = pData;

		pData = TREINTERPRETCAST( Node*, TREINTERPRETCAST( uintptr_t, pData ) + a_iSize );
	}

	m_LastNode.pNext = pNext;
	return pData;
}

// $Barnyard: FUNCTION 006c1990
void TFreeList::SetCapacity( TINT a_iNewCapacity )
{
	if ( m_iCapacity < a_iNewCapacity )
	{
#ifdef BARNYARD_COMMUNITY_PATCH
		if ( m_iCapacity == 0 )
			m_pMemoryHeap = g_pMemory->GetGlobalBlock();
#endif

		auto pNode = Allocate( a_iNewCapacity - m_iCapacity, m_uiItemSize );

		pNode->pNext     = m_LastNode.pNext;
		m_LastNode.pNext = pNode;
	}
}

// $Barnyard: FUNCTION 006c1950
void* TFreeList::New( TUINT a_uiSize )
{
	if ( a_uiSize != m_uiItemSize )
	{
		return TMalloc( a_uiSize, TNULL );
	}

	auto pNode = m_LastNode.pNext;

	if ( pNode != TNULL )
	{
		m_LastNode.pNext = pNode->pNext;
		return pNode;
	}
	else
	{
		return Allocate( m_iGrowSize, a_uiSize );
	}
}

// $Barnyard: FUNCTION 006c1880
void TFreeList::Delete( void* a_Ptr )
{
#ifdef BARNYARD_COMMUNITY_PATCH
	// NOTE: static objects destroyed after the shutdown would link nodes that are in the freed chunks
	if ( ms_bDeinitialised )
		return;
#endif // BARNYARD_COMMUNITY_PATCH

	Node* pNode = TSTATICCAST( Node, a_Ptr );

	if ( m_LastNode.pNext != TNULL )
	{
		pNode->pNext     = m_LastNode.pNext;
		m_LastNode.pNext = pNode;
	}
	else
	{
		m_LastNode.pNext = pNode;
		pNode->pNext     = TNULL;
	}
}

// $Barnyard: FUNCTION 006c1910
void TFreeList::DeinitialiseAll()
{
	for ( TFreeList* pList = ms_pLastList; pList != TNULL; pList = pList->m_pPrevList )
	{
		while ( Node* pChunk = pList->m_RootNode.pNext )
		{
			pList->m_RootNode.pNext = pChunk->pNext;
			TFree( pChunk );
		}

#ifdef BARNYARD_COMMUNITY_PATCH
		// NOTE: the original keeps the free nodes and the capacity, so the list would hand out freed memory
		pList->m_LastNode.pNext = TNULL;
		pList->m_iCapacity      = 0;
#endif // BARNYARD_COMMUNITY_PATCH
	}

#ifdef BARNYARD_COMMUNITY_PATCH
	ms_bDeinitialised = TTRUE;
#endif // BARNYARD_COMMUNITY_PATCH
}

TOSHI_NAMESPACE_END
