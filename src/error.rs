use nemesis::NemesisError;

/// Crate-level `Result` type backed by [`NemesisError`].
///
/// Used across all fallible [`crate::Lono`] and [`crate::LonoBuilder`] operations to report both
/// Rust-side validation failures (such as invalid indices or missing files) and errors bubbled up
/// from the underlying `LonoC` / `miniaudio` backend.
pub type LonoResult<T> = Result<T, NemesisError>;

pub fn new_lono_error<S>(msg: S) -> NemesisError
where
    S: AsRef<str>,
{
    NemesisError::new("Lono error", msg.as_ref())
}
