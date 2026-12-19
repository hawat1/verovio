/////////////////////////////////////////////////////////////////////////////
// Name:        castofffunctor.h
// Author:      David Bauer
// Created:     2023
// Copyright (c) Authors and others. All rights reserved.
// Modified for Folio, 2026-12-18: measure the header in force at a possible system start.
// Modified for Folio, 2026-12: with breaksSmartPb, an encoded pb ends the system and starts a new page in smart mode.
// Modified for Folio, 2026-12: in smart mode, CastOffSystemsFunctor starts no system inside a run of kept measures.
/////////////////////////////////////////////////////////////////////////////

#ifndef __VRV_CASTOFFFUNCTOR_H__
#define __VRV_CASTOFFFUNCTOR_H__

#include "functor.h"

namespace vrv {

//----------------------------------------------------------------------------
// CastOffSystemsFunctor
//----------------------------------------------------------------------------

/**
 * This class fills a page by adding systems with the appropriate length.
 * Adds all the pending objects when reaching the end.
 */
class CastOffSystemsFunctor : public DocFunctor {
public:
    /**
     * @name Constructors, destructors
     */
    ///@{
    CastOffSystemsFunctor(Page *page, Doc *doc, bool smart);
    virtual ~CastOffSystemsFunctor() = default;
    ///@}

    /*
     * Abstract base implementation
     */
    bool ImplementsEndInterface() const override { return true; }

    /*
     * Retrieve the leftover system
     */
    System *GetLeftoverSystem() const { return m_leftoverSystem; }

    /*
     * Set the system width
     */
    void SetSystemWidth(int width) { m_systemWidth = width; }

    /*
     * Functor interface
     */
    ///@{
    FunctorCode VisitDiv(Div *div) override;
    FunctorCode VisitEditorialElement(EditorialElement *editorialElement) override;
    FunctorCode VisitEnding(Ending *ending) override;
    FunctorCode VisitMeasure(Measure *measure) override;
    FunctorCode VisitPageElement(PageElement *pageElement) override;
    FunctorCode VisitPageMilestone(PageMilestoneEnd *pageMilestoneEnd) override;
    FunctorCode VisitPb(Pb *pb) override;
    FunctorCode VisitSb(Sb *sb) override;
    FunctorCode VisitScoreDef(ScoreDef *scoreDef) override;
    FunctorCode VisitSystem(System *system) override;
    FunctorCode VisitSystemEnd(System *system) override;
    FunctorCode VisitSystemElement(SystemElement *systemElement) override;
    FunctorCode VisitSystemMilestone(SystemMilestoneEnd *systemMilestoneEnd) override;
    ///@}

protected:
    //
private:
    /**
     * @name Folio: runs of kept measures (smart mode)
     * A run is a measure that is not kept and the measures after it that are kept with the measure before them
     * (Measure::IsKeptWithPrevious). The cast-off never starts a system inside a run.
     */
    ///@{
    /**
     * Whether the measure is kept on the same system as the measure before it. Never in a repeat ending, or right
     * after one: an ending is not part of a run.
     */
    bool IsKeptInRun(const Measure *measure) const;
    /**
     * Called where a new system is due before the pending elements and the measure (NULL from VisitPb). When the
     * first measure that would start it is kept, it moves the run to a new system, or keeps it on the current one
     * and starts the new system at the next measure that is not kept, if any. Returns false for an ordinary break.
     */
    bool BreakOutsideRun(Measure *measure, bool isLeftoverMeasure);
    /**
     * Called before the pending elements and the measure (NULL from VisitPb) are placed together: unless their first
     * measure is kept, they start a new run.
     */
    void UpdateRun(Measure *measure);
    /**
     * The measure's x in the horizontal layout the cast-off reads: the cached one when there is a cache.
     */
    int GetCastOffXRel(const Measure *measure) const;
    ///@}

public:
    //
private:
    // The system we are taking the content from
    System *m_contentSystem;
    // The page we are adding the system to
    Page *m_page;
    // The current system
    System *m_currentSystem;
    // The cumulated shift (m_drawingXRel of the first measure of the current system)
    int m_shift;
    // The system width
    int m_systemWidth;
    void PrepareSystemHeaders(System *system);
    std::pair<int, int> SignatureWidths(const ScoreDef *def) const;
    int GetHeaderWidth(const Measure *candidate) const;
    bool m_useHeaders = false;
    // The current scoreDef width
    int m_currentScoreDefWidth;
    // The pending elements (ScoreDef, Endings, etc.) to be placed at the beginning of a system
    ArrayOfObjects m_pendingElements;
    // Indicates to smartly use encoded system breaks
    bool m_smart;
    // The leftover system (last system with only one measure)
    System *m_leftoverSystem;
    // Folio: an encoded pb ends the current system, so the next measure starts a new one (smart mode, breaksSmartPb)
    bool m_pbBreak;
    // Folio: the first measure of the current run, and the first element placed with it, from which the run moves
    // (smart mode): the measure itself, or the first of the pending elements placed with it (a pending measure tied
    // to it, a scoreDef, an ending start, a section start or a pb)
    Measure *m_runFirstMeasure;
    Object *m_runFirstElement;
};

//----------------------------------------------------------------------------
// CastOffPagesFunctor
//----------------------------------------------------------------------------

/**
 * This class fills a document by adding pages with the appropriate length.
 */
class CastOffPagesFunctor : public DocFunctor {
public:
    /**
     * @name Constructors, destructors
     */
    ///@{
    CastOffPagesFunctor(Page *contentPage, Doc *doc, Page *currentPage);
    virtual ~CastOffPagesFunctor() = default;
    ///@}

    /*
     * Abstract base implementation
     */
    bool ImplementsEndInterface() const override { return true; }

    /*
     * Set the leftover system
     */
    void SetLeftoverSystem(System *system) { m_leftoverSystem = system; }

    /*
     * Set the page height
     */
    void SetPageHeight(int height) { m_pageHeight = height; }

    /*
     * Folio: start a new page with every system that an encoded pb leads (smart mode with breaksSmartPb)
     */
    void SetBreakAtPb(bool breakAtPb) { m_breakAtPb = breakAtPb; }

    /*
     * Functor interface
     */
    ///@{
    FunctorCode VisitPageEnd(Page *page) override;
    FunctorCode VisitPageElement(PageElement *pageElement) override;
    FunctorCode VisitPageMilestone(PageMilestoneEnd *pageMilestoneEnd) override;
    FunctorCode VisitScoreOrPartElement(ScoreOrPartElement *scoreOrPart) override;
    FunctorCode VisitSystem(System *system) override;
    ///@}

protected:
    //
private:
    /*
     * Returns the available height for system drawing on the current page
     */
    int GetAvailableDrawingHeight() const;

    /*
     * Folio: whether an encoded pb comes before the first measure of the system
     */
    bool IsLedByPb(const System *system) const;

public:
    //
private:
    // The page we are taking the content from
    Page *m_contentPage;
    // The current page
    Page *m_currentPage;
    // Indicates whether the current page is the first
    bool m_firstCastOffPage;
    // The cumulated shift (m_drawingYRel of the first system of the current page)
    int m_shift;
    // The page heights
    int m_pageHeight;
    int m_pgHeadHeight;
    int m_pgFootHeight;
    int m_pgHead2Height;
    int m_pgFoot2Height;
    // The leftover system (last system with only one measure)
    System *m_leftoverSystem;
    // The pending elements (Mdiv, ScoreOrPart) to be placed at the beginning of a page
    ArrayOfObjects m_pendingPageElements;
    // Folio: start a new page with every system that an encoded pb leads (smart mode, breaksSmartPb)
    bool m_breakAtPb;
};

//----------------------------------------------------------------------------
// CastOffEncodingFunctor
//----------------------------------------------------------------------------

/**
 * This class casts off the document according to the encoding provided (pb and sb).
 */
class CastOffEncodingFunctor : public DocFunctor {
public:
    /**
     * @name Constructors, destructors
     */
    ///@{
    CastOffEncodingFunctor(Doc *doc, Page *currentPage, bool usePages = true);
    virtual ~CastOffEncodingFunctor() = default;
    ///@}

    /*
     * Abstract base implementation
     */
    bool ImplementsEndInterface() const override { return false; }

    /*
     * Functor interface
     */
    ///@{
    FunctorCode VisitDiv(Div *div) override;
    FunctorCode VisitEditorialElement(EditorialElement *editorialElement) override;
    FunctorCode VisitEnding(Ending *ending) override;
    FunctorCode VisitMeasure(Measure *measure) override;
    FunctorCode VisitPageElement(PageElement *pageElement) override;
    FunctorCode VisitPageMilestone(PageMilestoneEnd *pageMilestoneEnd) override;
    FunctorCode VisitPb(Pb *pb) override;
    FunctorCode VisitSb(Sb *sb) override;
    FunctorCode VisitScoreDef(ScoreDef *scoreDef) override;
    FunctorCode VisitStaff(Staff *staff) override;
    FunctorCode VisitSystem(System *system) override;
    FunctorCode VisitSystemElement(SystemElement *systemElement) override;
    ///@}

protected:
    //
private:
    //
public:
    //
private:
    // The current page
    Page *m_currentPage;
    // The system we are taking the content from
    System *m_contentSystem;
    // The current system
    System *m_currentSystem;
    // Indicates if we want to use the pageBreaks from the document
    bool m_usePages;
};

//----------------------------------------------------------------------------
// UnCastOffFunctor
//----------------------------------------------------------------------------

/**
 * This class undoes the cast off for both pages and systems.
 * This is used by Doc::UnCastOffDoc for putting all pages / systems continously.
 */
class UnCastOffFunctor : public Functor {
public:
    /**
     * @name Constructors, destructors
     */
    ///@{
    UnCastOffFunctor(Page *page);
    virtual ~UnCastOffFunctor() = default;
    ///@}

    /*
     * Abstract base implementation
     */
    bool ImplementsEndInterface() const override { return false; }

    /*
     * Set the reset cache flag
     */
    void SetResetCache(bool resetCache) { m_resetCache = resetCache; }

    /*
     * Functor interface
     */
    ///@{
    FunctorCode VisitFloatingObject(FloatingObject *floatingObject) override;
    FunctorCode VisitMeasure(Measure *measure) override;
    FunctorCode VisitPageElement(PageElement *pageElement) override;
    FunctorCode VisitPageMilestone(PageMilestoneEnd *pageMilestoneEnd) override;
    FunctorCode VisitScoreOrPartElement(ScoreOrPartElement *scoreOrPart) override;
    FunctorCode VisitSystem(System *system) override;
    ///@}

protected:
    //
private:
    //
public:
    //
private:
    // The page we are adding systems to
    Page *m_page;
    // The system we are adding content to
    System *m_currentSystem;
    // Indicates if we need to reset the horizontal layout cache
    bool m_resetCache;
};

//----------------------------------------------------------------------------
// CastOffToSelectionFunctor
//----------------------------------------------------------------------------

/**
 * This class casts off a document to selection.
 * Moves everything before the selection to the first page, the selection to a second page,
 * and everything after the selection to a third page.
 */
class CastOffToSelectionFunctor : public DocFunctor {
public:
    /**
     * @name Constructors, destructors
     */
    ///@{
    CastOffToSelectionFunctor(Page *page, Doc *doc, const std::string &start, const std::string &end);
    virtual ~CastOffToSelectionFunctor() = default;
    ///@}

    /*
     * Abstract base implementation
     */
    bool ImplementsEndInterface() const override { return false; }

    /*
     * Functor interface
     */
    ///@{
    FunctorCode VisitDiv(Div *div) override;
    FunctorCode VisitEditorialElement(EditorialElement *editorialElement) override;
    FunctorCode VisitMeasure(Measure *measure) override;
    FunctorCode VisitPageElement(PageElement *pageElement) override;
    FunctorCode VisitPageMilestone(PageMilestoneEnd *pageMilestoneEnd) override;
    FunctorCode VisitScoreDef(ScoreDef *scoreDef) override;
    FunctorCode VisitSystem(System *system) override;
    FunctorCode VisitSystemElement(SystemElement *systemElement) override;
    FunctorCode VisitSystemMilestone(SystemMilestoneEnd *systemMilestoneEnd) override;
    ///@}

protected:
    //
private:
    //
public:
    //
private:
    // The system we are taking the content from
    System *m_contentSystem;
    // The page we are adding systems to
    Page *m_page;
    // The current system
    System *m_currentSystem;
    // The start measure ID of the selection
    std::string m_start;
    // The end measure ID of the selection
    std::string m_end;
    // Indicates whether we are currently in the selection range
    bool m_isSelection;
};

} // namespace vrv

#endif // __VRV_CASTOFFFUNCTOR_H__
