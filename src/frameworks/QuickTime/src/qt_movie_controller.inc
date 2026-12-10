/* Clean-room implementation from the public Movie Controller contracts.
 * Included in QuickTime.c so Movie storage and clock helpers remain private.
 * This subset controls a non-visible movie clock; it does not draw controls,
 * decode samples, or claim to render media. */
struct qt_controller {
    Movie movie;
    Boolean looping;
    Boolean palindrome;
    struct qt_controller *next;
};
static struct qt_controller *mc_list;
static Component mc_component;
static pthread_once_t mc_once = PTHREAD_ONCE_INIT;

static Boolean mc_movie_looping(Movie movie)
{
    for (struct qt_controller *c = mc_list; c; c = c->next)
        if (c->movie == movie && c->looping) return 1;
    return 0;
}

static Boolean mc_movie_palindrome(Movie movie)
{
    for (struct qt_controller *c = mc_list; c; c = c->next)
        if (c->movie == movie && c->looping && c->palindrome) return 1;
    return 0;
}

static void mc_detach_movie(Movie movie)
{
    /* A controller does not own its Movie. Detach before the Movie address
     * can be reused; later actions must not reach a different Movie. */
    for (struct qt_controller *c = mc_list; c; c = c->next)
        if (c->movie == movie) c->movie = NULL;
}

static ComponentResult mc_action(struct qt_controller *c, short action, void *p)
{
    if (!c || !c->movie) return invalidMovie;
    if (!movie_lookup(c->movie)) return movies_error;
    switch (action) {
    case mcActionIdle:
        MoviesTask(c->movie, 0);
        return movies_error;
    case mcActionPlay:
        /* Fixed is a scalar carried in the pointer-sized argument. */
        SetMovieRate(c->movie, (Fixed)(intptr_t)p);
        return movies_error;
    case mcActionGoToTime:
        SetMovieTime(c->movie, (const TimeRecord *)p);
        return movies_error;
    case mcActionSetLooping:
        /* Synchronize under the old policy before switching it. */
        MoviesTask(c->movie, 0);
        if (movies_error) return movies_error;
        c->looping = (uintptr_t)p != 0;
        return movie_audio_restart(movie_lookup(c->movie));
    case mcActionSetLoopIsPalindrome:
        MoviesTask(c->movie, 0);
        if (movies_error) return movies_error;
        c->palindrome = (uintptr_t)p != 0;
        return movie_audio_restart(movie_lookup(c->movie));
    case mcActionGetLoopIsPalindrome:
        if (!p) return paramErr;
        *(Boolean *)p = c->palindrome;
        return noErr;
    case mcActionGetLooping:
        if (!p) return paramErr;
        *(Boolean *)p = c->looping;
        return noErr;
    case mcActionGetPlayRate:
        if (!p) return paramErr;
        *(Fixed *)p = GetMovieRate(c->movie);
        return movies_error;
    default:
        return unimpErr;
    }
}

static ComponentResult mc_entry(ComponentParameters *cp, Handle storage)
{
    if (!cp) return paramErr;
    if (cp->what == kComponentOpenSelect) {
        if (cp->paramSize != sizeof(long)) return paramErr;
        Handle h = NewHandleClear(sizeof(struct qt_controller));
        if (!h) return memFullErr;
        /* The registry retains the data pointer until component close. */
        HLock(h);
        struct qt_controller *c = (struct qt_controller *)*h;
        c->next = mc_list;
        mc_list = c;
        SetComponentInstanceStorage((ComponentInstance)cp->params[0], h);
        return noErr;
    }
    if (cp->what == kComponentCloseSelect) {
        if (storage) {
            struct qt_controller *c = (struct qt_controller *)*storage;
            struct MovieStorage *movie = c->movie ? *movie_slot(c->movie) : NULL;
            if (movie) movie_clock_sync(movie);
            struct qt_controller **slot = &mc_list;
            while (*slot && *slot != c) slot = &(*slot)->next;
            if (*slot) *slot = c->next;
            DisposeHandle(storage);
            if (movie) return movie_audio_restart(movie);
        }
        return noErr;
    }
    if (cp->what == kComponentVersionSelect) return 0x00010000;
    if (cp->what == kComponentCanDoSelect) {
        if (cp->paramSize != 2 * sizeof(long)) return 0;
        short selector = (short)cp->params[0];
        return selector == kMCDoActionSelect ||
               selector == kComponentOpenSelect ||
               selector == kComponentCloseSelect ||
               selector == kComponentVersionSelect ||
               selector == kComponentCanDoSelect;
    }
    if (cp->what != kMCDoActionSelect) return badComponentSelector;
    if (cp->paramSize != 3 * sizeof(long)) return paramErr;
    if (!storage || !*storage) return badComponentInstance;
    /* Darling's i386 Component Manager uses reverse long argument slots,
     * with the ComponentInstance in the final slot (Components.h). */
    const long *args = (const long *)((const char *)cp + offsetof(ComponentParameters, params));
    return mc_action((struct qt_controller *)*storage, (short)args[1], (void *)args[0]);
}

static void mc_register(void)
{
    /* A Darling component, without claiming an Apple subtype identity. */
    ComponentDescription desc = { 'play', 0, 'darl', 0, 0 };
    mc_component = RegisterComponent(&desc, mc_entry, registerComponentGlobal, NULL, NULL, NULL);
}

MovieController NewMovieController(Movie movie, const Rect *movieRect, long flags)
{
    if (!movie_lookup(movie)) return NULL;
    if (!movieRect) { movies_error = paramErr; return NULL; }
    /* Drawing, frames, badges and scaling require a visual implementation.
     * Reject them instead of returning an apparently successful controller. */
    if (!(flags & mcNotVisible) || (flags & ~(mcNotVisible | mcTopLeftMovie))) {
        movies_error = unimpErr;
        return NULL;
    }
    Rect box;
    GetMovieBox(movie, &box);
    if (movies_error) return NULL;
    pthread_once(&mc_once, mc_register);
    if (!mc_component) { movies_error = memFullErr; return NULL; }
    MovieController controller = NULL;
    movies_error = OpenAComponent(mc_component, &controller);
    if (movies_error) return NULL;
    Handle h = GetComponentInstanceStorage(controller);
    if (!h || !*h) {
        CloseComponent(controller);
        movies_error = badComponentInstance;
        return NULL;
    }
    ((struct qt_controller *)*h)->movie = movie;
    return controller;
}

ComponentResult MCDoAction(MovieController controller, short action, void *params)
{
    /* Use the registered component dispatch, including for foreign instances.
     * No fabricated controller handles and no unchecked handle dereferences. */
    struct {
        UInt8 flags, paramSize;
        SInt16 what;
        long params[3];
    } request = { 0, 3 * sizeof(long), kMCDoActionSelect,
                  { (long)params, action, (long)controller } };
    return CallComponentDispatch((ComponentParameters *)&request);
}

void DisposeMovieController(MovieController controller)
{
    ComponentResult result = CloseComponent(controller);
    /* Component Manager errors are 32-bit and must not be silently narrowed
     * to an unrelated 16-bit Movie Toolbox error. */
    movies_error = result ? paramErr : noErr;
}
